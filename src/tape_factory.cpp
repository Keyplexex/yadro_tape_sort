#include "tape_factory.h"

FileTapeFactory::FileTapeFactory(TapeDelays delays) : delays_(std::move(delays)) {}

std::unique_ptr<ITape> FileTapeFactory::open_read(const std::filesystem::path& path) {
    return std::make_unique<FileTape>(path, FileTape::Mode::Read, delays_);
}

std::unique_ptr<ITape> FileTapeFactory::open_write(const std::filesystem::path& path) {
    return std::make_unique<FileTape>(path, FileTape::Mode::Write, delays_);
}
