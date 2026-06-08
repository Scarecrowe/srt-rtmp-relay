#pragma once

#include "srt_rtmp_relay/Config.h"
#include "srt_rtmp_relay/Session.h"

#include <atomic>
#include <mutex>
#include <string>
#include <unordered_map>

namespace relay {

class AppContext {
public:
    explicit AppContext(Config config);

    const Config& config() const;

    bool running() const;
    void stop();

    void register_publisher(const std::string& stream_id, const SessionPtr& session);
    SessionPtr find_publisher(const std::string& stream_id);
    void remove_publisher_if_current(const std::string& stream_id, const SessionPtr& session);

private:
    Config config_;
    std::atomic<bool> running_{true};
    std::unordered_map<std::string, SessionPtr> publishers_;
    std::mutex publishers_mutex_;
};

} // namespace relay
