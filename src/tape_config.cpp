#include "tape_config.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace {

std::string trim(std::string s) {
    auto ok = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), ok));
    s.erase(std::find_if(s.rbegin(), s.rend(), ok).base(), s.end());
    return s;
}

bool parse_ms(const std::string& value, long long& out) {
    try {
        std::size_t idx = 0;
        const long long v = std::stoll(value, &idx, 10);
        if (idx != value.size() || v < 0) {
            return false;
        }
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

bool parse_bytes(const std::string& value, std::size_t& out) {
    try {
        std::size_t idx = 0;
        const unsigned long long v = std::stoull(value, &idx, 10);
        if (idx != value.size()) {
            return false;
        }
        out = static_cast<std::size_t>(v);
        return true;
    } catch (...) {
        return false;
    }
}

}

std::optional<AppConfig> load_config_from_file(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) {
        return std::nullopt;
    }
    AppConfig cfg{};
    std::string line;
    while (std::getline(in, line)) {
        const auto hash = line.find('#');
        if (hash != std::string::npos) {
            line = line.substr(0, hash);
        }
        line = trim(line);
        if (line.empty()) {
            continue;
        }
        const auto eq = line.find('=');
        if (eq == std::string::npos) {
            return std::nullopt;
        }
        std::string key = trim(line.substr(0, eq));
        std::string val = trim(line.substr(eq + 1));
        std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });

        long long ms = 0;
        std::size_t bytes = 0;
        if (key == "read_delay_ms") {
            if (!parse_ms(val, ms)) {
                throw std::runtime_error("invalid read_delay_ms in " + path.string());
            }
            cfg.delays.read = std::chrono::milliseconds(ms);
        } else if (key == "write_delay_ms") {
            if (!parse_ms(val, ms)) {
                throw std::runtime_error("invalid write_delay_ms in " + path.string());
            }
            cfg.delays.write = std::chrono::milliseconds(ms);
        } else if (key == "shift_delay_ms") {
            if (!parse_ms(val, ms)) {
                throw std::runtime_error("invalid shift_delay_ms in " + path.string());
            }
            cfg.delays.shift = std::chrono::milliseconds(ms);
        } else if (key == "rewind_delay_ms") {
            if (!parse_ms(val, ms)) {
                throw std::runtime_error("invalid rewind_delay_ms in " + path.string());
            }
            cfg.delays.rewind = std::chrono::milliseconds(ms);
        } else if (key == "memory_limit_bytes") {
            if (!parse_bytes(val, bytes)) {
                throw std::runtime_error("invalid memory_limit_bytes in " + path.string());
            }
            cfg.memory_limit_bytes = bytes;
        } else if (key == "tmp_dir") {
            cfg.tmp_dir = val;
        } else if (key == "merge_streams_max") {
            if (!parse_bytes(val, bytes)) {
                throw std::runtime_error("invalid merge_streams_max in " + path.string());
            }
            cfg.merge_streams_max = bytes;
        } else {
            throw std::runtime_error("unknown config key in " + path.string() + ": " + key);
        }
    }
    return cfg;
}

AppConfig load_config(int argc, char** argv) {
    const char* path = nullptr;
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--config") {
            if (i + 1 >= argc) {
                throw std::runtime_error("--config requires a path");
            }
            path = argv[++i];
        }
    }
    if (path != nullptr) {
        const auto loaded = load_config_from_file(path);
        if (!loaded) {
            throw std::runtime_error(std::string("cannot read config: ") + path);
        }
        return *loaded;
    }
    if (auto opt = load_config_from_file("tape_sort.conf")) {
        return *opt;
    }
    return AppConfig{};
}
