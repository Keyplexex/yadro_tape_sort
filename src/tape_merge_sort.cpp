#include "tape_merge_sort.h"

#include "tape_factory.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr std::size_t kMinReserveBytes = 4096;

std::size_t chunk_element_capacity(std::size_t memory_limit_bytes) {
    const std::size_t elem = sizeof(std::int32_t);
    if (memory_limit_bytes <= kMinReserveBytes + elem) {
        return 1;
    }
    return (memory_limit_bytes - kMinReserveBytes) / elem;
}

std::size_t merge_fan_in_from_memory(std::size_t memory_limit_bytes) {
    constexpr std::size_t kPerStreamBytes = 512;
    const std::size_t raw = memory_limit_bytes / kPerStreamBytes;
    return std::max<std::size_t>(2, std::min<std::size_t>(raw, 4096));
}

std::size_t effective_merge_fan_in(const AppConfig& cfg) {
    std::size_t fan_in = merge_fan_in_from_memory(cfg.memory_limit_bytes);
    if (cfg.merge_streams_max > 0 && cfg.merge_streams_max < fan_in) {
        fan_in = cfg.merge_streams_max;
    }
    if (fan_in < 2) {
        fan_in = 2;
    }
    return fan_in;
}

void assert_input_size_valid(const std::filesystem::path& input_path) {
    std::error_code ec;
    const auto bytes = std::filesystem::file_size(input_path, ec);
    if (ec) {
        throw std::runtime_error("file_size failed for input: " + ec.message());
    }
    if (bytes % sizeof(std::int32_t) != 0) {
        throw std::runtime_error("input file size is not a multiple of 4 bytes");
    }
}

void assert_output_same_length_as_input(
    const std::filesystem::path& input_path,
    const std::filesystem::path& output_path) {
    std::error_code ec;
    const auto in_bytes = std::filesystem::file_size(input_path, ec);
    if (ec) {
        throw std::runtime_error("file_size failed for input: " + ec.message());
    }
    const auto out_bytes = std::filesystem::file_size(output_path, ec);
    if (ec) {
        throw std::runtime_error("file_size failed for output: " + ec.message());
    }
    if (in_bytes != out_bytes) {
        throw std::runtime_error(
            "output size does not match input: " + std::to_string(out_bytes) + " vs "
            + std::to_string(in_bytes));
    }
}

void copy_tape(ITape& src, ITape& dst) {
    src.rewind();
    dst.rewind();
    bool first = true;
    for (;;) {
        std::int32_t v = 0;
        if (!src.read(v)) {
            break;
        }
        if (!first && !dst.shift_forward()) {
            throw std::runtime_error("shift_forward failed on output tape");
        }
        if (!dst.write(v)) {
            throw std::runtime_error("write failed on output tape");
        }
        first = false;
        if (!src.shift_forward()) {
            break;
        }
    }
}

void copy_path_to_path(
    const std::filesystem::path& from,
    const std::filesystem::path& to,
    ITapeFactory& factory) {
    auto src = factory.open_read(from);
    auto dst = factory.open_write(to);
    copy_tape(*src, *dst);
}

void write_sorted_run(
    const std::vector<std::int32_t>& buf,
    const std::filesystem::path& path,
    ITapeFactory& factory) {
    auto tape = factory.open_write(path);
    tape->rewind();
    for (std::size_t i = 0; i < buf.size(); ++i) {
        if (!tape->write(buf[i])) {
            throw std::runtime_error("write failed: " + path.string());
        }
        if (i + 1 < buf.size() && !tape->shift_forward()) {
            throw std::runtime_error("shift_forward after write: " + path.string());
        }
    }
}

void merge_tapes_to_path(
    const std::vector<std::filesystem::path>& inputs,
    const std::filesystem::path& output,
    ITapeFactory& factory) {
    std::vector<std::unique_ptr<ITape>> readers;
    readers.reserve(inputs.size());
    for (const auto& p : inputs) {
        readers.push_back(factory.open_read(p));
        readers.back()->rewind();
    }

    struct Item {
        std::int32_t value;
        std::size_t index;
        bool operator>(const Item& other) const {
            if (value != other.value) {
                return value > other.value;
            }
            return index > other.index;
        }
    };

    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> pq;

    for (std::size_t i = 0; i < readers.size(); ++i) {
        std::int32_t v = 0;
        if (readers[i]->read(v)) {
            pq.push(Item{v, i});
        }
    }

    auto out = factory.open_write(output);
    out->rewind();
    bool first_out = true;

    while (!pq.empty()) {
        const Item top = pq.top();
        pq.pop();
        if (!first_out && !out->shift_forward()) {
            throw std::runtime_error("output shift_forward failed");
        }
        if (!out->write(top.value)) {
            throw std::runtime_error("output write failed");
        }
        first_out = false;

        ITape& src = *readers[top.index];
        if (src.shift_forward()) {
            std::int32_t v = 0;
            if (src.read(v)) {
                pq.push(Item{v, top.index});
            }
        }
    }
}

}

void sort_tape_files(
    const std::filesystem::path& input_path,
    const std::filesystem::path& output_path,
    const AppConfig& cfg) {
    std::filesystem::create_directories(cfg.tmp_dir);
    assert_input_size_valid(input_path);

    FileTapeFactory factory(cfg.delays);
    const std::size_t chunk_elems = chunk_element_capacity(cfg.memory_limit_bytes);
    const std::size_t fan_in = effective_merge_fan_in(cfg);

    auto input = factory.open_read(input_path);
    input->rewind();

    std::vector<std::filesystem::path> runs;
    std::uint64_t run_id = 0;

    for (;;) {
        std::vector<std::int32_t> buf;
        buf.reserve(chunk_elems);
        while (buf.size() < chunk_elems) {
            std::int32_t v = 0;
            if (!input->read(v)) {
                break;
            }
            buf.push_back(v);
            if (!input->shift_forward()) {
                break;
            }
        }
        if (buf.empty()) {
            break;
        }
        std::sort(buf.begin(), buf.end());
        const auto run_path = cfg.tmp_dir / ("run_" + std::to_string(run_id++) + ".bin");
        write_sorted_run(buf, run_path, factory);
        runs.push_back(run_path);
    }

    if (runs.empty()) {
        auto out = factory.open_write(output_path);
        out->rewind();
        assert_output_same_length_as_input(input_path, output_path);
        return;
    }

    if (runs.size() == 1) {
        copy_path_to_path(runs[0], output_path, factory);
        std::error_code ec;
        std::filesystem::remove(runs[0], ec);
        assert_output_same_length_as_input(input_path, output_path);
        return;
    }

    std::uint64_t merge_gen = 0;
    while (runs.size() > 1) {
        std::vector<std::filesystem::path> next;
        for (std::size_t i = 0; i < runs.size(); i += fan_in) {
            const std::size_t end = std::min(i + fan_in, runs.size());
            std::vector<std::filesystem::path> batch(
                runs.begin() + static_cast<std::ptrdiff_t>(i),
                runs.begin() + static_cast<std::ptrdiff_t>(end));
            if (batch.size() == 1) {
                next.push_back(batch[0]);
                continue;
            }
            const auto merged = cfg.tmp_dir / ("m_" + std::to_string(merge_gen++) + ".bin");
            merge_tapes_to_path(batch, merged, factory);
            next.push_back(merged);
            for (const auto& old : batch) {
                std::error_code ec;
                std::filesystem::remove(old, ec);
            }
        }
        runs = std::move(next);
    }

    copy_path_to_path(runs[0], output_path, factory);
    std::error_code ec;
    std::filesystem::remove(runs[0], ec);
    assert_output_same_length_as_input(input_path, output_path);
}
