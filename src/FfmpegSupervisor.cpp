#include "srt_rtmp_relay/FfmpegSupervisor.h"
#include "srt_rtmp_relay/Constants.h"
#include "srt_rtmp_relay/Logger.h"

#include <chrono>
#include <csignal>
#include <string>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

namespace relay {
namespace {

pid_t spawn_ffmpeg_process(int srt_port, const std::string& stream_id, const std::string& output_url) {
    std::string input_url = "srt://127.0.0.1:" + std::to_string(srt_port) + "?streamid=" + stream_id;

    pid_t pid = fork();
    if (pid == 0) {
        execlp("ffmpeg", "ffmpeg",
               "-loglevel", "info",
               "-i", input_url.c_str(),
               "-c", "copy",
               "-f", "flv",
               output_url.c_str(),
               static_cast<char*>(nullptr));
        _exit(127);
    }

    return pid;
}

} // namespace

void ffmpeg_supervisor(AppContext& app, SessionPtr session) {
    const std::string output = app.config().rtmp_base + "/" + session->key;

    while (app.running() && session->publisher_connected && session->ffmpeg_should_run) {
        pid_t pid = spawn_ffmpeg_process(app.config().srt_port, session->stream_id, output);

        log_info("[FFMPEG] Spawned pid=" + std::to_string(pid) + " streamid='" + session->stream_id + "'");
        log_info("[FFMPEG] Input:  srt://127.0.0.1:" + std::to_string(app.config().srt_port) + "?streamid=" + session->stream_id);
        log_info("[FFMPEG] Output: " + output);

        while (app.running() && session->publisher_connected && session->ffmpeg_should_run) {
            int status = 0;
            pid_t result = waitpid(pid, &status, WNOHANG);
            if (result == pid) {
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        if (kill(pid, 0) == 0) {
            kill(pid, SIGTERM);
            int status = 0;
            waitpid(pid, &status, 0);
        }

        log_info("[FFMPEG] Supervisor stopping streamid='" + session->stream_id + "'");

        if (!(app.running() && session->publisher_connected && session->ffmpeg_should_run)) {
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(FFMPEG_RESTART_DELAY_MS));
    }
}

} // namespace relay
