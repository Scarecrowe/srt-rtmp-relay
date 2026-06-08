#include "srt_rtmp_relay/SrtHelpers.h"

#include <cstring>

namespace relay {

std::string get_stream_id(SRTSOCKET socket) {
    char buffer[512] = {0};
    int length = sizeof(buffer);

    if (srt_getsockopt(socket, 0, SRTO_STREAMID, buffer, &length) == SRT_ERROR) {
        return "";
    }

    return std::string(buffer, strnlen(buffer, sizeof(buffer)));
}

std::string extract_key_from_stream_id(const std::string& stream_id) {
    auto slash = stream_id.find('/');
    if (slash == std::string::npos || slash + 1 >= stream_id.size()) {
        return "unknown";
    }

    return stream_id.substr(slash + 1);
}

bool is_closed_or_broken(SRTSOCKET socket) {
    SRT_SOCKSTATUS status = srt_getsockstate(socket);
    return status == SRTS_BROKEN || status == SRTS_CLOSED || status == SRTS_NONEXIST;
}

} // namespace relay
