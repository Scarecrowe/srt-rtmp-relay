#pragma once

#include "srt_rtmp_relay/AppContext.h"
#include "srt_rtmp_relay/Session.h"

namespace relay {

void ffmpeg_supervisor(AppContext& app, SessionPtr session);

} // namespace relay
