#pragma once

#include <string>

namespace relay {

std::string now_timestamp();
void log_info(const std::string& message);
void log_warn(const std::string& message);

} // namespace relay
