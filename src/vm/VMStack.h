#pragma once

#include <array>
#include <cstdint>

namespace harmony {
template <typename ElementType, std::size_t Size>
class VMStack {
    using Stack_ = std::array<ElementType, Size>;
public:
    auto push(const ElementType element) -> void { *stack_top_++ = element; }
    auto adjust_ptr(const std::int64_t adder) -> void { stack_top_ += adder; }
    auto pop() -> ElementType { return *--stack_top_; }
    auto pop_amount(const std::size_t sz) -> void { stack_top_ -= sz; }
    auto peek(const long long index) const -> ElementType { return stack_top_[-index - 1]; }
    auto ref_peek(const long long index) -> ElementType& { return stack_top_[-index - 1]; }
    auto top() const -> ElementType { return stack_top_[-1]; }
    auto ref_top() -> ElementType& { return stack_top_[-1]; }
    auto push_beneath(std::size_t index, std::uint64_t element) -> void;
    auto swap_top() -> void { std::swap(*stack_top_, stack_top_[-1]); }
    auto top_ptr() -> ElementType* { return stack_top_; }
    auto top_ptr() const -> const ElementType* { return stack_top_; }

    auto begin() -> ElementType* { return &stack_[0]; }
    auto begin() const -> const ElementType* { return &stack_[0]; }
    auto end() -> ElementType* { return stack_top_; }
    auto end() const -> const ElementType* { return stack_top_; }
private:
    Stack_ stack_{};
    ElementType* stack_top_ = stack_.data();
};

template<typename ElementType, std::size_t Size>
auto VMStack<ElementType, Size>::push_beneath(const std::size_t index, const std::uint64_t element) -> void {
    auto target = stack_top_ - index;
    for (auto it = stack_top_; it != target; --it)
        *it = it[-1];
    *target = element;
    ++stack_top_;
}
}



