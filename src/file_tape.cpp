#include "file_tape.h"

#include "tape_int32_codec.h"

#include <chrono>
#include <limits>
#include <thread>

namespace {

constexpr std::size_t kElemBytes = sizeof(std::int32_t);

bool read_element(std::fstream& file, std::int32_t& value) {
    char buf[kElemBytes];
    file.read(buf, static_cast<std::streamsize>(kElemBytes));
    if (file.gcount() != static_cast<std::streamsize>(kElemBytes)) {
        return false;
    }
    value = int32_from_le(buf);
    return true;
}

void write_element(std::fstream& file, std::int32_t value) {
    char buf[kElemBytes];
    int32_to_le(value, buf);
    file.write(buf, static_cast<std::streamsize>(kElemBytes));
}

std::ios::openmode open_flags(FileTape::Mode mode) {
    switch (mode) {
        case FileTape::Mode::Read:
            return std::ios::binary | std::ios::in;
        case FileTape::Mode::Write:
            return std::ios::binary | std::ios::out | std::ios::trunc;
    }
    return std::ios::binary;
}

}

FileTape::FileTape(const std::filesystem::path& path, Mode mode, TapeDelays delays)
    : path_(path), mode_(mode), delays_(std::move(delays)) {
    file_.open(path_, open_flags(mode_));
    if (!file_.is_open()) {
        throw std::runtime_error("failed to open tape file: " + path_.string());
    }
    if (mode_ == Mode::Read) {
        file_.seekg(0, std::ios::end);
        const auto end = file_.tellg();
        if (end < 0) {
            throw std::runtime_error("tellg failed: " + path_.string());
        }
        const auto bytes = static_cast<std::uintmax_t>(end);
        if (bytes % sizeof(std::int32_t) != 0) {
            throw std::runtime_error("tape file size is not a multiple of 4: " + path_.string());
        }
        if (bytes / sizeof(std::int32_t) > std::numeric_limits<std::size_t>::max()) {
            throw std::runtime_error("tape file too large: " + path_.string());
        }
        elements_ = static_cast<std::size_t>(bytes / sizeof(std::int32_t));
        file_.seekg(0, std::ios::beg);
        pos_ = 0;
    } else {
        elements_ = 0;
        pos_ = 0;
    }
}

void FileTape::sleep_read() const {
    if (delays_.read.count() > 0) {
        std::this_thread::sleep_for(delays_.read);
    }
}

void FileTape::sleep_write() const {
    if (delays_.write.count() > 0) {
        std::this_thread::sleep_for(delays_.write);
    }
}

void FileTape::sleep_shift() const {
    if (delays_.shift.count() > 0) {
        std::this_thread::sleep_for(delays_.shift);
    }
}

void FileTape::sleep_rewind() const {
    if (delays_.rewind.count() > 0) {
        std::this_thread::sleep_for(delays_.rewind);
    }
}

bool FileTape::read(std::int32_t& value) {
    sleep_read();
    if (pos_ >= elements_) {
        return false;
    }
    file_.seekg(static_cast<std::streamoff>(pos_ * kElemBytes), std::ios::beg);
    return read_element(file_, value);
}

bool FileTape::write(std::int32_t value) {
    sleep_write();
    if (mode_ == Mode::Read) {
        return false;
    }
    file_.seekp(static_cast<std::streamoff>(pos_ * kElemBytes), std::ios::beg);
    write_element(file_, value);
    if (!file_.good()) {
        return false;
    }
    file_.flush();
    if (pos_ + 1 > elements_) {
        elements_ = pos_ + 1;
    }
    return true;
}

void FileTape::rewind() {
    sleep_rewind();
    pos_ = 0;
    file_.clear();
    file_.seekg(0, std::ios::beg);
    file_.seekp(0, std::ios::beg);
}

bool FileTape::shift_forward() {
    sleep_shift();
    if (mode_ == Mode::Read) {
        if (pos_ >= elements_) {
            return false;
        }
    }
    ++pos_;
    return true;
}

bool FileTape::shift_backward() {
    sleep_shift();
    if (pos_ == 0) {
        return false;
    }
    --pos_;
    return true;
}

std::size_t FileTape::position() const {
    return pos_;
}

std::size_t FileTape::element_count() const {
    return elements_;
}
