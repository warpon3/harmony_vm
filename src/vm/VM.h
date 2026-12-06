#pragma once

#include <utility>
#include <cstdint>
#include <vector>
#include <string_view>
#include <memory>
#include <expected>

#include "VMStack.h"
#include "LocalStore.h"

namespace harmony {
struct NativeFunction {
    void(*function_ptr)(std::uint64_t* args);
    std::size_t argc;
    std::int64_t adjustment;
};

enum class ExitStatus {
    OK,
    ERR,
    UNKNOWN_OPCODE,
    FILE_OPEN_ERROR,
    ARGUMENT_ERROR,
    VM_OBJECT_ERROR,
    LIBRARY_ERROR
};

class VM {
    constexpr static std::size_t OPERAND_STACK_SIZE = 1024;
    constexpr static std::size_t LOCAL_STORE_SIZE = 1024 * 1024 / sizeof(std::uint64_t); // 1MB
    constexpr static std::size_t CALL_STACK_SIZE = 1024;

public:
    explicit VM(std::vector<std::uint8_t> bytecode) noexcept;

    static auto from_file(std::string_view path) noexcept -> std::expected<VM, const char*>;

    auto run() -> void;

    [[nodiscard]]
    auto get_status() const -> ExitStatus { return status_; }

    [[nodiscard]]
    auto get_program_counter() const -> std::size_t { return instruction_pointer_ - bytecode_.data(); }

    [[nodiscard]]
    auto construction_failed() const -> const char* { return error_; }

    auto push_args(std::size_t argc, char** argv) -> void;

    // debug
    [[nodiscard]]
    auto get_instruction_pointer() const -> const std::uint8_t* { return instruction_pointer_; }

    [[nodiscard]]
    auto get_program_base() const -> const std::uint8_t* { return bytecode_.data(); }

    [[nodiscard]]
    auto bytecode_size() const -> std::size_t { return bytecode_.size(); }
private:
    // Natives
    auto native_call(std::size_t idx) -> void;

    VMStack<std::uint64_t, OPERAND_STACK_SIZE> operand_stack_;
    VMStack<std::uint8_t*, CALL_STACK_SIZE> call_stack_;

    LocalStore locals_{LOCAL_STORE_SIZE};

    std::vector<std::uint8_t> bytecode_;
    std::uint8_t* instruction_pointer_;
    std::uint8_t* program_byte_;

    std::vector<NativeFunction> natives_;

    ExitStatus status_ = ExitStatus::OK;

    const char* error_ = nullptr;
};
}
