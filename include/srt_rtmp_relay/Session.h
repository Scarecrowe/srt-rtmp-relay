#pragma once

#include <atomic>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include <srt/srt.h>

namespace relay {

struct Session {
    std::string stream_id;
    std::string key;
    SRTSOCKET publisher = SRT_INVALID_SOCK;

    std::set<SRTSOCKET> readers;
    std::mutex readers_mutex;

    std::deque<std::vector<std::uint8_t>> prebuffer;
    std::mutex prebuffer_mutex;

    std::atomic<bool> publisher_connected{false};
    std::atomic<bool> ffmpeg_should_run{true};
};

using SessionPtr = std::shared_ptr<Session>;

} // namespace relay
