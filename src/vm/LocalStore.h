#pragma once

#include <vector>
#include <cstdint>

namespace harmony {
class LocalStore {
    using Store_ = std::vector<std::uint64_t>;

public:
    explicit LocalStore(const std::size_t amount_of_slots)
        : locals_(amount_of_slots) {}

    auto add_frame(const std::int64_t size) -> void { frame_pointer_ += size; }
    auto remove_frame(const std::int64_t size) -> void { frame_pointer_ -= size; }
    auto get_from_frame(const std::int64_t index) -> std::uint64_t& { return frame_pointer_[-index]; }
    auto get_from_begin(const std::int64_t index) -> std::uint64_t& { return locals_[index]; }
private:
    Store_ locals_;
    Store_::iterator frame_pointer_ = locals_.begin();
};
}

