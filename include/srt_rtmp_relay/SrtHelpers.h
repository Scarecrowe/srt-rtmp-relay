#pragma once

#include <string>

#include <srt/srt.h>

namespace relay {

std::string get_stream_id(SRTSOCKET socket);
std::string extract_key_from_stream_id(const std::string& stream_id);
bool is_closed_or_broken(SRTSOCKET socket);

} // namespace relay
