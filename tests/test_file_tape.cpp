#include "file_tape.h"
#include "tape_int32_codec.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>

#include <vector>

namespace {

class FileTapeTest : public ::testing::Test {
protected:
    void SetUp() override {
        path_ = std::filesystem::temp_directory_path() / "tape_unit_test.bin";
        std::filesystem::remove(path_);
    }

    void TearDown() override { std::filesystem::remove(path_); }

    std::filesystem::path path_;
};

TapeDelays no_delays() {
    return TapeDelays{};
}

void write_int32_file(const std::filesystem::path& p, const std::vector<std::int32_t>& data) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    for (std::int32_t v : data) {
        char buf[4];
        int32_to_le(v, buf);
        out.write(buf, sizeof(buf));
    }
}

} 

TEST_F(FileTapeTest, ReadSequential) {
    write_int32_file(path_, {10, 20, 30});
    FileTape tape(path_, FileTape::Mode::Read, no_delays());
    ASSERT_EQ(tape.element_count(), 3u);

    tape.rewind();
    std::int32_t v = 0;
    ASSERT_TRUE(tape.read(v));
    EXPECT_EQ(v, 10);
    ASSERT_TRUE(tape.shift_forward());
    ASSERT_TRUE(tape.read(v));
    EXPECT_EQ(v, 20);
    ASSERT_TRUE(tape.shift_forward());
    ASSERT_TRUE(tape.read(v));
    EXPECT_EQ(v, 30);
    ASSERT_TRUE(tape.shift_forward());
    ASSERT_FALSE(tape.read(v));
    ASSERT_FALSE(tape.shift_forward());
}

TEST_F(FileTapeTest, WriteSequential) {
    {
        FileTape tape(path_, FileTape::Mode::Write, no_delays());
        tape.rewind();
        ASSERT_TRUE(tape.write(7));
        ASSERT_TRUE(tape.shift_forward());
        ASSERT_TRUE(tape.write(8));
    }
    FileTape read_back(path_, FileTape::Mode::Read, no_delays());
    ASSERT_EQ(read_back.element_count(), 2u);
    std::int32_t a = 0;
    read_back.rewind();
    ASSERT_TRUE(read_back.read(a));
    EXPECT_EQ(a, 7);
    ASSERT_TRUE(read_back.shift_forward());
    ASSERT_TRUE(read_back.read(a));
    EXPECT_EQ(a, 8);
}

TEST_F(FileTapeTest, RewindAndBackward) {
    write_int32_file(path_, {1, 2});
    FileTape tape(path_, FileTape::Mode::Read, no_delays());
    tape.rewind();
    std::int32_t v = 0;
    ASSERT_TRUE(tape.read(v));
    ASSERT_TRUE(tape.shift_forward());
    ASSERT_TRUE(tape.read(v));
    EXPECT_EQ(v, 2);
    ASSERT_TRUE(tape.shift_backward());
    ASSERT_TRUE(tape.read(v));
    EXPECT_EQ(v, 1);
    tape.rewind();
    ASSERT_TRUE(tape.read(v));
    EXPECT_EQ(v, 1);
}

TEST_F(FileTapeTest, ReadWriteWithNonZeroDelay) {
    TapeDelays delays{};
    delays.shift = std::chrono::milliseconds(1);

    write_int32_file(path_, {100, 200, 300, 400, 500});
    {
        FileTape tape(path_, FileTape::Mode::Read, delays);
        tape.rewind();
        std::int32_t v = 0;
        for (int i = 0; i < 5; ++i) {
            ASSERT_TRUE(tape.read(v)) << "Failed to read at index " << i;
            EXPECT_EQ(v, (i + 1) * 100);
            if (i < 4) ASSERT_TRUE(tape.shift_forward());
        }
        ASSERT_TRUE(tape.shift_forward());
        EXPECT_FALSE(tape.read(v));
        EXPECT_FALSE(tape.shift_forward());
    }
}