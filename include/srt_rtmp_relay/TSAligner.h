#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace relay {

class TSAligner {
public:
    void push(const std::uint8_t* data, std::size_t length);
    bool pop_packet(std::vector<std::uint8_t>& out);

private:
    std::vector<std::uint8_t> buffer_;
};

} // namespace relay
