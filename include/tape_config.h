#pragma once

#include "tape_delays.h"

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>

struct AppConfig {
    TapeDelays delays;
    std::size_t memory_limit_bytes = 4 * 1024 * 1024;
    std::filesystem::path tmp_dir = "tmp";
    std::size_t merge_streams_max = 0;
};

std::optional<AppConfig> load_config_from_file(const std::filesystem::path& path);
AppConfig load_config(int argc, char** argv);
