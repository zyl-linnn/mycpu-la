#pragma once

#include <cstdint>
#include <string>

namespace mycpu {

struct RunOptions {
    enum class Mode {
        Single,
        Pipeline,
    };

    Mode mode = Mode::Pipeline;
    bool trace = false;
    bool stats = false;
    bool help = false;
    bool selftest = false;
    bool demo = false;
    bool terminal_game = false;
    bool terminal_game_demo = false;
    std::string elf_path;
    std::string init_state_path;
    std::string difftest_dump_path;
    std::string difftest_compare_path;
    std::uint64_t mem_size_mb = 256;
    std::uint64_t max_cycles = 100000;
    int gdb_port = -1;
};

RunOptions ParseOptions(int argc, char** argv);
std::string BuildHelpText();

}  // namespace mycpu
