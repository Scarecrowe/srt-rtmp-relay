#pragma once

#include "srt_rtmp_relay/AppContext.h"

namespace relay {

class RelayServer {
public:
    explicit RelayServer(AppContext& app);
    int run();

private:
    void handle_client(SRTSOCKET client);
    void handle_publisher(SRTSOCKET client, const std::string& stream_id);
    void handle_reader(SRTSOCKET client, const std::string& stream_id);
    void ingest_loop(SessionPtr session);

    AppContext& app_;
};

} // namespace relay
