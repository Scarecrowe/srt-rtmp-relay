#include "srt_rtmp_relay/TSAligner.h"
#include "srt_rtmp_relay/Constants.h"

#include <algorithm>

namespace relay {

void TSAligner::push(const std::uint8_t* data, std::size_t length) {
    buffer_.insert(buffer_.end(), data, data + length);
}

bool TSAligner::pop_packet(std::vector<std::uint8_t>& out) {
    while (buffer_.size() >= TS_PACKET_SIZE) {
        auto sync = std::find(buffer_.begin(), buffer_.end(), 0x47);
        if (sync == buffer_.end()) {
            buffer_.clear();
            return false;
        }

        if (sync != buffer_.begin()) {
            buffer_.erase(buffer_.begin(), sync);
            if (buffer_.size() < TS_PACKET_SIZE) {
                return false;
            }
        }

        out.assign(buffer_.begin(), buffer_.begin() + TS_PACKET_SIZE);
        buffer_.erase(buffer_.begin(), buffer_.begin() + TS_PACKET_SIZE);
        return true;
    }

    return false;
}

} // namespace relay
