#include "srt_rtmp_relay/AppContext.h"

namespace relay {

AppContext::AppContext(Config config) : config_(std::move(config)) {}

const Config& AppContext::config() const {
    return config_;
}

bool AppContext::running() const {
    return running_.load();
}

void AppContext::stop() {
    running_ = false;
}

void AppContext::register_publisher(const std::string& stream_id, const SessionPtr& session) {
    std::lock_guard<std::mutex> lock(publishers_mutex_);
    publishers_[stream_id] = session;
}

SessionPtr AppContext::find_publisher(const std::string& stream_id) {
    std::lock_guard<std::mutex> lock(publishers_mutex_);
    auto it = publishers_.find(stream_id);
    return it == publishers_.end() ? nullptr : it->second;
}

void AppContext::remove_publisher_if_current(const std::string& stream_id, const SessionPtr& session) {
    std::lock_guard<std::mutex> lock(publishers_mutex_);
    auto it = publishers_.find(stream_id);
    if (it != publishers_.end() && it->second == session) {
        publishers_.erase(it);
    }
}

} // namespace relay
