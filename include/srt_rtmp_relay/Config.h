#pragma once

#include <string>

namespace relay {

struct Config {
    int srt_port = 10000;
    std::string rtmp_base = "rtmp://127.0.0.1/live";

    static Config from_environment();
};

} // namespace relay
