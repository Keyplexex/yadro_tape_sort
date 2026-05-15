#pragma once

#include "tape_delays.h"
#include "tape_interface.h"

#include <filesystem>
#include <fstream>

class FileTape : public ITape {
public:
    enum class Mode { Read, Write };

    FileTape(const std::filesystem::path& path, Mode mode, TapeDelays delays);

    bool read(std::int32_t& value) override;
    bool write(std::int32_t value) override;
    void rewind() override;
    bool shift_forward() override;
    bool shift_backward() override;
    std::size_t position() const override;
    std::size_t element_count() const override;

private:
    void sleep_read() const;
    void sleep_write() const;
    void sleep_shift() const;
    void sleep_rewind() const;

    std::filesystem::path path_;
    Mode mode_;
    TapeDelays delays_;
    mutable std::fstream file_;
    std::size_t pos_{0};
    std::size_t elements_{0};
};
