#pragma once

#include <string>

namespace mycpu {

void LogInfo(const std::string& msg);
void LogWarn(const std::string& msg);
void LogError(const std::string& msg);

}  // namespace mycpu
