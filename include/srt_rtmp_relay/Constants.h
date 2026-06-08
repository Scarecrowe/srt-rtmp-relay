#pragma once

#include <cstddef>

namespace relay {

constexpr int DEFAULT_SRT_PORT = 10000;
constexpr int LISTEN_BACKLOG = 16;
constexpr int READER_IDLE_MS = 100;
constexpr int FFMPEG_RESTART_DELAY_MS = 1000;
constexpr std::size_t TS_PACKET_SIZE = 188;
constexpr std::size_t TS_PREBUFFER_PACKETS = 4096; // about 770 KB

} // namespace relay
