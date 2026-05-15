#include "tape_config.h"
#include "tape_merge_sort.h"

#include <filesystem>
#include <iostream>
#include <string_view>
#include <vector>

int main(int argc, char** argv) {
    try {
        std::vector<std::string_view> positional;
        for (int i = 1; i < argc; ++i) {
            if (std::string_view(argv[i]) == "--config") {
                if (i + 1 >= argc) {
                    std::cerr << "missing value for --config\n";
                    return 2;
                }
                ++i;
                continue;
            }
            positional.push_back(argv[i]);
        }

        if (positional.size() != 2) {
            std::cerr << "usage: " << argv[0] << " <input.bin> <output.bin> [--config path]\n";
            return 2;
        }

        const AppConfig cfg = load_config(argc, argv);
        sort_tape_files(std::filesystem::path(std::string(positional[0])),
            std::filesystem::path(std::string(positional[1])), cfg);
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << '\n';
        return 1;
    }
}
