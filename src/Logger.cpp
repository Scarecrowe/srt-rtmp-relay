#include "srt_rtmp_relay/Logger.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <sstream>

namespace relay {
namespace {
std::mutex g_log_mutex;
}

std::string now_timestamp() {
    using namespace std::chrono;

    auto now = system_clock::now();
    auto itt = system_clock::to_time_t(now);
    auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::tm tm{};
    localtime_r(&itt, &tm);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%H:%M:%S") << '.'
        << std::setw(3) << std::setfill('0') << ms.count();
    return oss.str();
}

void log_info(const std::string& message) {
    std::lock_guard<std::mutex> lock(g_log_mutex);
    std::cout << now_timestamp() << ' ' << message << std::endl;
}

void log_warn(const std::string& message) {
    std::lock_guard<std::mutex> lock(g_log_mutex);
    std::cerr << now_timestamp() << ' ' << message << std::endl;
}

} // namespace relay
