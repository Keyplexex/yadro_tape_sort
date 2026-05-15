#pragma once

#include "tape_config.h"

#include <filesystem>

void sort_tape_files(
    const std::filesystem::path& input_path,
    const std::filesystem::path& output_path,
    const AppConfig& cfg);
