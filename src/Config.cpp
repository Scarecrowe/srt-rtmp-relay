#include "srt_rtmp_relay/Config.h"
#include "srt_rtmp_relay/Constants.h"

#include <cstdlib>

namespace relay {

Config Config::from_environment() {
    Config config;
    config.srt_port = DEFAULT_SRT_PORT;

    if (const char* env = std::getenv("RTMP_BASE"); env && *env) {
        config.rtmp_base = env;
    }

    if (const char* env = std::getenv("SRT_PORT"); env && *env) {
        config.srt_port = std::atoi(env);
        if (config.srt_port <= 0) {
            config.srt_port = DEFAULT_SRT_PORT;
        }
    }

    return config;
}

} // namespace relay
