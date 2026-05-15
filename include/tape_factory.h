#pragma once

#include "file_tape.h"
#include "tape_delays.h"
#include "tape_interface.h"

#include <filesystem>
#include <memory>

class ITapeFactory {
public:
    virtual ~ITapeFactory() = default;

    virtual std::unique_ptr<ITape> open_read(const std::filesystem::path& path) = 0;
    virtual std::unique_ptr<ITape> open_write(const std::filesystem::path& path) = 0;
};

class FileTapeFactory : public ITapeFactory {
public:
    explicit FileTapeFactory(TapeDelays delays);

    std::unique_ptr<ITape> open_read(const std::filesystem::path& path) override;
    std::unique_ptr<ITape> open_write(const std::filesystem::path& path) override;

private:
    TapeDelays delays_;
};
