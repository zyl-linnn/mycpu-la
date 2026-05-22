#include "util/log.h"

#include <iostream>

namespace mycpu {

void LogInfo(const std::string& msg) {
    std::cout << "[INFO] " << msg << '\n';
}

void LogWarn(const std::string& msg) {
    std::cout << "[WARN] " << msg << '\n';
}

void LogError(const std::string& msg) {
    std::cerr << "[ERR ] " << msg << '\n';
}

}  // namespace mycpu
