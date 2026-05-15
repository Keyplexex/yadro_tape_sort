#include "tape_merge_sort.h"
#include "file_tape.h"
#include "tape_config.h"
#include "tape_int32_codec.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>

#include <random>
#include <vector>

namespace {

void write_bin(const std::filesystem::path& p, const std::vector<std::int32_t>& data) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    for (std::int32_t v : data) {
        char buf[4];
        int32_to_le(v, buf);
        out.write(buf, sizeof(buf));
    }
}

std::vector<std::int32_t> read_bin(const std::filesystem::path& p) {
    FileTape tape(p, FileTape::Mode::Read, TapeDelays{});
    tape.rewind();
    std::vector<std::int32_t> out;
    for (;;) {
        std::int32_t v = 0;
        if (!tape.read(v)) {
            break;
        }
        out.push_back(v);
        if (!tape.shift_forward()) {
            break;
        }
    }
    return out;
}

class MergeSortTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        tmp_ = std::filesystem::temp_directory_path()
            / ("tape_sort_test_" + std::to_string(stamp));
        std::filesystem::create_directories(tmp_);
        in_ = tmp_ / "in.bin";
        out_ = tmp_ / "out.bin";
    }

    void TearDown() override {
        std::error_code ec;
        std::filesystem::remove_all(tmp_, ec);
    }

    AppConfig low_memory_cfg() const {
        AppConfig cfg;
        cfg.tmp_dir = tmp_;
        cfg.memory_limit_bytes = 32;
        return cfg;
    }

    std::filesystem::path tmp_;
    std::filesystem::path in_;
    std::filesystem::path out_;
};

} 

TEST_F(MergeSortTest, SortsRandomData) {
    std::vector<std::int32_t> data(400);
    std::mt19937 gen(42);
    std::uniform_int_distribution<std::int32_t> dist(-1000000, 1000000);
    for (auto& x : data) {
        x = dist(gen);
    }
    write_bin(in_, data);
    sort_tape_files(in_, out_, low_memory_cfg());
    auto sorted = read_bin(out_);
    ASSERT_EQ(sorted.size(), data.size());
    std::sort(data.begin(), data.end());
    EXPECT_EQ(sorted, data);
}

TEST_F(MergeSortTest, EmptyInput) {
    write_bin(in_, {});
    sort_tape_files(in_, out_, low_memory_cfg());
    EXPECT_TRUE(read_bin(out_).empty());
}

TEST_F(MergeSortTest, SingleElement) {
    write_bin(in_, {42});
    sort_tape_files(in_, out_, low_memory_cfg());
    auto v = read_bin(out_);
    ASSERT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0], 42);
}

TEST_F(MergeSortTest, RejectsMisalignedInput) {
    {
        std::ofstream f(in_, std::ios::binary);
        f.put(1);
        f.put(2);
    }
    EXPECT_THROW(sort_tape_files(in_, out_, low_memory_cfg()), std::runtime_error);
}

TEST_F(MergeSortTest, MultiPhaseMergeWithMemoryLimit64) {
    AppConfig cfg;
    cfg.tmp_dir = tmp_;
    cfg.memory_limit_bytes = 64; 

    std::vector<std::int32_t> data(80);
    std::mt19937 gen(777);
    std::uniform_int_distribution<std::int32_t> dist(-10000, 10000);
    for (auto& x : data) x = dist(gen);

    write_bin(in_, data);
    sort_tape_files(in_, out_, cfg);

    auto sorted = read_bin(out_);
    ASSERT_EQ(sorted.size(), data.size());
    std::sort(data.begin(), data.end());
    EXPECT_EQ(sorted, data);

    int leftover_files = 0;
    for (auto& entry : std::filesystem::directory_iterator(tmp_)) {
        std::string name = entry.path().filename().string();
        if (name != "in.bin" && name != "out.bin") {
            ++leftover_files;
        }
    }
    EXPECT_EQ(leftover_files, 0) << "Some tmp files exist";
}

TEST(ConfigParsingTest, RejectsUnknownKey) {
    std::filesystem::path cfg_path = std::filesystem::temp_directory_path() / "test_unknown.conf";
    {
        std::ofstream f(cfg_path);
        f << "unknown_parameter_xyz = 42\n";
    }

    EXPECT_THROW(load_config_from_file(cfg_path), std::exception);
    std::filesystem::remove(cfg_path);
}

TEST(ConfigParsingTest, RejectsBrokenValue) {
    std::filesystem::path cfg_path = std::filesystem::temp_directory_path() / "test_bad_val.conf";
    {
        std::ofstream f(cfg_path);
        f << "memory_limit_bytes = not_a_number\n";
    }

    EXPECT_THROW(load_config_from_file(cfg_path), std::exception);
    std::filesystem::remove(cfg_path);
}