#include "srt_rtmp_relay/AppContext.h"
#include "srt_rtmp_relay/Config.h"
#include "srt_rtmp_relay/RelayServer.h"

#include <csignal>
#include <memory>

namespace {
std::unique_ptr<relay::AppContext> g_app;

void signal_handler(int) {
    if (g_app) {
        g_app->stop();
    }
}
} // namespace

int main() {
    auto config = relay::Config::from_environment();
    g_app = std::make_unique<relay::AppContext>(config);

    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    relay::RelayServer server(*g_app);
    return server.run();
}
