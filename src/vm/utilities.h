#pragma once

#include <cstring>
#include <cstdint>

namespace harmony::utilities {
template <typename T>
auto read_const(const std::uint8_t* val_from_code) -> T {
    T val;
    std::memcpy(&val, val_from_code, sizeof(T));
    return val;
}
}
