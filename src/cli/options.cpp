#include "cli/options.h"

#include <stdexcept>
#include <string>

namespace mycpu {

namespace {

bool MatchPrefix(const std::string& arg, const std::string& key) {
    return arg.rfind(key, 0) == 0;
}

std::string ValueAfterEquals(const std::string& arg) {
    const auto pos = arg.find('=');
    if (pos == std::string::npos || pos + 1 >= arg.size()) {
        throw std::runtime_error("missing value after '=': " + arg);
    }
    return arg.substr(pos + 1);
}

}  // namespace

RunOptions ParseOptions(int argc, char** argv) {
    RunOptions options;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "--help" || arg == "-h") {
            options.help = true;
        } else if (arg == "--demo") {
            options.demo = true;
        } else if (arg == "--selftest") {
            options.selftest = true;
        } else if (arg == "--terminal-game") {
            options.terminal_game = true;
        } else if (arg == "--terminal-game-demo") {
            options.terminal_game_demo = true;
        } else if (arg == "--trace") {
            options.trace = true;
        } else if (arg == "--stats") {
            options.stats = true;
        } else if (MatchPrefix(arg, "--mode=")) {
            const auto mode = ValueAfterEquals(arg);
            if (mode == "single") {
                options.mode = RunOptions::Mode::Single;
            } else if (mode == "pipeline") {
                options.mode = RunOptions::Mode::Pipeline;
            } else {
                throw std::runtime_error("invalid mode: " + mode);
            }
        } else if (MatchPrefix(arg, "--elf=")) {
            options.elf_path = ValueAfterEquals(arg);
        } else if (MatchPrefix(arg, "--init-state=")) {
            options.init_state_path = ValueAfterEquals(arg);
        } else if (MatchPrefix(arg, "--difftest-dump=")) {
            options.difftest_dump_path = ValueAfterEquals(arg);
        } else if (MatchPrefix(arg, "--difftest-compare=")) {
            options.difftest_compare_path = ValueAfterEquals(arg);
        } else if (MatchPrefix(arg, "--mem-size=")) {
            options.mem_size_mb = std::stoull(ValueAfterEquals(arg));
        } else if (MatchPrefix(arg, "--max-cycles=")) {
            options.max_cycles = std::stoull(ValueAfterEquals(arg));
        } else if (MatchPrefix(arg, "--gdb-port=")) {
            options.gdb_port = std::stoi(ValueAfterEquals(arg));
        } else {
            throw std::runtime_error("unknown option: " + arg);
        }
    }

    if (!options.difftest_dump_path.empty() && !options.difftest_compare_path.empty()) {
        throw std::runtime_error("--difftest-dump and --difftest-compare cannot be used together");
    }

    return options;
}

std::string BuildHelpText() {
    return
        "mycpu_la options:\n"
        "  --help, -h                Show help\n"
        "  --mode=single|pipeline    Select run mode (default: pipeline)\n"
        "  --elf=<path>              Load ELF64 file\n"
        "  --init-state=<path>       Load initial state (key=value: pc/r0..r31/optional csr)\n"
        "  --difftest-dump=<path>    Dump per-step ref trace (pc + gpr + key csr)\n"
        "  --difftest-compare=<path> Compare against ref trace (pc + gpr + key csr)\n"
        "  --mem-size=<MB>           RAM size in MB (default: 256)\n"
        "  --max-cycles=<N>          Stop after N cycles (default: 100000)\n"
        "  --trace                   Enable instruction trace\n"
        "  --stats                   Print statistics\n"
        "  --demo                    Run full built-in demo flow\n"
        "  --selftest                Run built-in instruction self tests\n"
        "  --terminal-game           Run interactive terminal game demo\n"
        "  --terminal-game-demo      Run scripted terminal game demo\n"
        "  --gdb-port=<port>         Enable minimal GDB remote stub\n";
}

}  // namespace mycpu
