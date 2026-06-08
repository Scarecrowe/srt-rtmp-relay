#include "srt_rtmp_relay/RelayServer.h"

#include "srt_rtmp_relay/Constants.h"
#include "srt_rtmp_relay/FfmpegSupervisor.h"
#include "srt_rtmp_relay/Logger.h"
#include "srt_rtmp_relay/SrtHelpers.h"
#include "srt_rtmp_relay/TSAligner.h"

#include <arpa/inet.h>
#include <chrono>
#include <cstdint>
#include <netinet/in.h>
#include <string>
#include <thread>
#include <vector>

namespace relay {
namespace {

std::vector<std::vector<std::uint8_t>> snapshot_prebuffer(const SessionPtr& session) {
    std::lock_guard<std::mutex> lock(session->prebuffer_mutex);
    return {session->prebuffer.begin(), session->prebuffer.end()};
}

} // namespace

RelayServer::RelayServer(AppContext& app) : app_(app) {}

int RelayServer::run() {
    srt_startup();

    SRTSOCKET server = srt_create_socket();
    int yes = 1;
    srt_setsockopt(server, 0, SRTO_REUSEADDR, &yes, sizeof(yes));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(app_.config().srt_port);
    address.sin_addr.s_addr = INADDR_ANY;

    if (srt_bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SRT_ERROR) {
        log_warn("[SRT] bind failed");
        return 1;
    }

    if (srt_listen(server, LISTEN_BACKLOG) == SRT_ERROR) {
        log_warn("[SRT] listen failed");
        return 1;
    }

    log_info("[SRT] Listening on port " + std::to_string(app_.config().srt_port) +
             " | RTMP_BASE='" + app_.config().rtmp_base + "'");

    while (app_.running()) {
        sockaddr_storage their_addr{};
        int addrlen = sizeof(their_addr);
        SRTSOCKET client = srt_accept(server, reinterpret_cast<sockaddr*>(&their_addr), &addrlen);

        if (client == SRT_INVALID_SOCK) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }

        handle_client(client);
    }

    srt_close(server);
    srt_cleanup();
    return 0;
}

void RelayServer::handle_client(SRTSOCKET client) {
    std::string stream_id = get_stream_id(client);

    if (stream_id.empty()) {
        log_warn("[SRT] Rejecting empty streamid");
        srt_close(client);
        return;
    }

    bool is_reader = app_.find_publisher(stream_id) != nullptr;

    log_info("[SRT] Accepted sock=" + std::to_string(static_cast<int>(client)) +
             " streamid='" + stream_id + "' role=" + (is_reader ? "READER" : "PUBLISHER"));

    if (is_reader) {
        std::thread(&RelayServer::handle_reader, this, client, stream_id).detach();
    } else {
        std::thread(&RelayServer::handle_publisher, this, client, stream_id).detach();
    }
}

void RelayServer::handle_publisher(SRTSOCKET client, const std::string& stream_id) {
    auto session = std::make_shared<Session>();
    session->stream_id = stream_id;
    session->key = extract_key_from_stream_id(stream_id);
    session->publisher = client;
    session->publisher_connected = true;
    session->ffmpeg_should_run = true;

    app_.register_publisher(stream_id, session);

    log_info("[PUBLISHER] Connected streamid='" + stream_id + "' sock=" +
             std::to_string(static_cast<int>(client)) + " key='" + session->key + "'");

    std::thread(ffmpeg_supervisor, std::ref(app_), session).detach();
    ingest_loop(session);

    log_info("[PUBLISHER] Marking publisher disconnected streamid='" + stream_id + "'");
    session->publisher_connected = false;
    session->ffmpeg_should_run = false;

    {
        std::lock_guard<std::mutex> lock(session->readers_mutex);
        for (auto reader : session->readers) {
            srt_close(reader);
        }
        session->readers.clear();
    }

    srt_close(client);
    app_.remove_publisher_if_current(stream_id, session);

    log_info("[PUBLISHER] Disconnected streamid='" + stream_id + "'");
}

void RelayServer::handle_reader(SRTSOCKET client, const std::string& stream_id) {
    SessionPtr session = app_.find_publisher(stream_id);
    if (!session) {
        log_warn("[READER] No publisher for streamid='" + stream_id + "'");
        srt_close(client);
        return;
    }

    auto prebuffer = snapshot_prebuffer(session);
    if (!prebuffer.empty()) {
        log_info("[READER] Sending prebuffer streamid='" + stream_id + "' packets=" + std::to_string(prebuffer.size()));
        for (const auto& packet : prebuffer) {
            if (srt_sendmsg(client, reinterpret_cast<const char*>(packet.data()), static_cast<int>(packet.size()), -1, 0) == SRT_ERROR) {
                int err = srt_getlasterror(nullptr);
                log_warn("[READER] Prebuffer send failed streamid='" + stream_id + "' err=" + std::to_string(err));
                srt_close(client);
                return;
            }
        }
    }

    {
        std::lock_guard<std::mutex> lock(session->readers_mutex);
        session->readers.insert(client);
        log_info("[READER] Connected streamid='" + stream_id + "' sock=" +
                 std::to_string(static_cast<int>(client)) + " readers=" + std::to_string(session->readers.size()));
    }

    while (app_.running() && session->publisher_connected && session->ffmpeg_should_run) {
        std::this_thread::sleep_for(std::chrono::milliseconds(READER_IDLE_MS));
        if (is_closed_or_broken(client)) {
            break;
        }
    }

    log_info("[READER] Exiting loop streamid='" + stream_id +
             "' publisher_running=" + std::string(session->publisher_connected ? "true" : "false") +
             " ffmpeg_should_run=" + std::string(session->ffmpeg_should_run ? "true" : "false") +
             " sockstate=" + std::to_string(static_cast<int>(srt_getsockstate(client))));

    {
        std::lock_guard<std::mutex> lock(session->readers_mutex);
        session->readers.erase(client);
    }

    srt_close(client);
    log_info("[READER] Disconnected streamid='" + stream_id + "'");
}

void RelayServer::ingest_loop(SessionPtr session) {
    log_info("[PUBLISHER] ingest_loop started streamid='" + session->stream_id + "'");

    TSAligner aligner;
    std::vector<std::uint8_t> recvbuf(1316 * 4);
    bool logged_first_recv = false;
    bool logged_first_ts = false;
    std::uint64_t ts_sent = 0;

    while (app_.running() && session->publisher_connected) {
        int n = srt_recvmsg(session->publisher, reinterpret_cast<char*>(recvbuf.data()), static_cast<int>(recvbuf.size()));
        if (n <= 0) {
            int err = srt_getlasterror(nullptr);
            SRT_SOCKSTATUS status = srt_getsockstate(session->publisher);
            log_warn("[PUBLISHER] srt_recvmsg ended n=" + std::to_string(n) +
                     " err=" + std::to_string(err) +
                     " sockstate=" + std::to_string(static_cast<int>(status)) +
                     " streamid='" + session->stream_id + "'");
            break;
        }

        if (!logged_first_recv) {
            log_info("[PUBLISHER] First recv streamid='" + session->stream_id + "' bytes=" + std::to_string(n));
            logged_first_recv = true;
        }

        aligner.push(recvbuf.data(), static_cast<std::size_t>(n));
        std::vector<std::uint8_t> packet;

        while (aligner.pop_packet(packet)) {
            if (!logged_first_ts) {
                log_info("[PUBLISHER] First TS packet streamid='" + session->stream_id + "'");
                logged_first_ts = true;
            }

            {
                std::lock_guard<std::mutex> lock(session->prebuffer_mutex);
                session->prebuffer.emplace_back(packet);
                if (session->prebuffer.size() > TS_PREBUFFER_PACKETS) {
                    session->prebuffer.pop_front();
                }
            }

            std::lock_guard<std::mutex> lock(session->readers_mutex);
            for (auto it = session->readers.begin(); it != session->readers.end();) {
                if (srt_sendmsg(*it, reinterpret_cast<const char*>(packet.data()), static_cast<int>(packet.size()), -1, 0) == SRT_ERROR) {
                    int err = srt_getlasterror(nullptr);
                    log_warn("[PUBLISHER] srt_sendmsg failed streamid='" + session->stream_id +
                             "' reader_sock=" + std::to_string(static_cast<int>(*it)) +
                             " err=" + std::to_string(err));
                    srt_close(*it);
                    it = session->readers.erase(it);
                    continue;
                }
                ++it;
            }

            if (!session->readers.empty()) {
                ts_sent++;
                if (ts_sent == 1 || ts_sent % 500 == 0) {
                    log_info("[PUBLISHER] Sent TS packets streamid='" + session->stream_id +
                             "' count=" + std::to_string(ts_sent) +
                             " readers=" + std::to_string(session->readers.size()));
                }
            }
        }
    }

    log_info("[PUBLISHER] ingest_loop returned streamid='" + session->stream_id + "'");
}

} // namespace relay
