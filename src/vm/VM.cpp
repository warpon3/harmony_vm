#include <print>
#include <cstdint>
#include <cmath>
#include <fstream>
#include <string_view>
#include <vector>
#include <memory>
#include <dlfcn.h>
#include <cstring>

#include <harmony/Opcode.h>

#include "VM.h"
#include "utilities.h"

namespace harmony {
namespace {
    /*
    [[ start_loc ]]
        [[ f_count ]] : u32
        [[ lib_count ]] : u8 // library
            [[ lib_name.so ]] : char[]
            [[ f_count ]] : u16
            [[ symbol + '\0' ]] : char[]
            [[ argc ]] : u8
            [[ retc || adjustment ]] : u8 (didn't think alot about this one)
            [[ -||- ]]
    [[ program ]]
    */
    struct ParsedHeader {
        std::vector<NativeFunction> natives;
        std::size_t header_bytecode_size;
    };

    auto import_natives(const std::vector<std::uint8_t>& bytecode) -> ParsedHeader {
        const std::uint8_t* header_it = bytecode.data() + sizeof(std::uint64_t); // from entry
        const auto fn_count = utilities::read_const<std::uint32_t>(header_it);
        header_it += sizeof(std::uint32_t);

        ParsedHeader parsed_header;
        parsed_header.natives.reserve(fn_count);

        const std::size_t lib_count = *header_it++;
        for (std::size_t lib_idx = 0; lib_idx < lib_count; ++lib_idx) {
            void* library = dlopen(reinterpret_cast<const char*>(header_it), RTLD_LAZY);
            header_it += std::strlen(reinterpret_cast<const char*>(header_it)) + 1;

            const std::size_t lib_fn_count = utilities::read_const<std::uint16_t>(header_it);
            header_it += sizeof(std::uint16_t);

            for (std::size_t fn_idx = 0; fn_idx < lib_fn_count; ++fn_idx) {
                NativeFunction fn;

                fn.function_ptr = reinterpret_cast<void(*)(std::uint64_t*)>(dlsym(library, reinterpret_cast<const char*>(header_it)));
                header_it += std::strlen(reinterpret_cast<const char*>(header_it)) + 1;

                fn.argc = *header_it++;
                fn.adjustment = static_cast<std::int8_t>(*header_it++);

                parsed_header.natives.emplace_back(fn);
            }
        }

        parsed_header.header_bytecode_size = header_it - bytecode.data();

        return parsed_header;
    }
}

VM::VM(std::vector<std::uint8_t> bytecode)
    : bytecode_{std::move(bytecode)} {
    using namespace utilities;

    auto [natives, header_size] = import_natives(bytecode_);

    natives_ = std::move(natives);

    const auto entry = read_const<std::uint64_t>(bytecode_.data());
    if (entry > bytecode_.size() - header_size)
        throw std::runtime_error("The entry point defined in the segment goes past the program!");

    program_byte_ = bytecode_.data() + header_size;
    instruction_pointer_ = program_byte_ + entry;
}

auto VM::from_file(std::string_view path) -> VM {
    std::ifstream bytecode_file(path.data(), std::ios::binary | std::ios::ate);
    if (!bytecode_file.is_open())
        throw std::runtime_error("Could not open file!");

    const std::streamsize file_size = bytecode_file.tellg();
    bytecode_file.seekg(0, std::ios::beg);

    std::vector<std::uint8_t> bytecode(file_size);

    bytecode_file.read(reinterpret_cast<std::istream::char_type*>(bytecode.data()), file_size);
    bytecode_file.close();

    try {
        return VM{std::move(bytecode)};
    }
    catch (...) {
        throw;
    }
}

auto VM::native_call(const std::size_t idx) -> void {
    const auto[
        fn_ptr,
        argc,
        adjustment
        ] = natives_[idx];

    fn_ptr(operand_stack_.top_ptr() - argc);

    operand_stack_.adjust_ptr(adjustment);
}

auto VM::run() -> void {
    /* TODO: Make this goto dispatch
     * it is just horrible
     * altough it WAS easier to test out the vm with a switch
    */

    using namespace utilities;

    while (true) {
        switch (static_cast<Opcode>(*instruction_pointer_++)) {
            case Opcode::PUSH_CONST:
                operand_stack_.push(read_const<std::uint64_t>(instruction_pointer_));
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            case Opcode::ADDI: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a + b);
                break;
            }
            case Opcode::ECHO_STACK: {
                std::size_t counter = 0;
                for (const auto operand : operand_stack_)
                    std::println("Operand #{} = {}", counter++, operand);
                break;
            }
            case Opcode::ECHO_STACK_F: {
                std::size_t counter = 0;
                for (const auto operand : operand_stack_)
                    std::println("Operand #{} = {}", counter++, std::bit_cast<double>(operand));
                break;
            }
            case Opcode::LOAD_FRAME:
                operand_stack_.push(locals_.get_from_frame(read_const<std::uint64_t>(instruction_pointer_)));
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            case Opcode::LOAD_PROG:
                operand_stack_.push(locals_.get_from_begin(read_const<std::uint64_t>(instruction_pointer_)));
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            case Opcode::POP:
                operand_stack_.pop();
                break;
            case Opcode::POP_AMOUNT:
                operand_stack_.pop_amount(read_const<std::uint64_t>(instruction_pointer_));
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            case Opcode::DUP:
                operand_stack_.push(operand_stack_.top());
                break;
            case Opcode::DUP_CONST:
                operand_stack_.push_beneath(read_const<std::uint64_t>(instruction_pointer_), operand_stack_.top());
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            case Opcode::SWAP:
                operand_stack_.swap_top();
                break;
            case Opcode::STORE_FRAME:
                locals_.get_from_frame(read_const<std::uint64_t>(instruction_pointer_)) = operand_stack_.pop();
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            case Opcode::STORE_PROG:
                locals_.get_from_begin(read_const<std::uint64_t>(instruction_pointer_)) = operand_stack_.pop();
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            case Opcode::SUBI: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a - b);
                break;
            }
            case Opcode::MULI: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a * b);
                break;
            }
            case Opcode::DIVI: {
                const auto b = static_cast<std::int64_t>(operand_stack_.pop());
                const auto a = static_cast<std::int64_t>(operand_stack_.pop());
                operand_stack_.push(a / b);
                break;
            }
            case Opcode::DIVU: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a / b);
                break;
            }
            case Opcode::MODI: {
                const auto b = static_cast<std::int64_t>(operand_stack_.pop());
                const auto a = static_cast<std::int64_t>(operand_stack_.pop());
                operand_stack_.push(a % b);
                break;
            }
            case Opcode::MODU: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a % b);
                break;
            }
            case Opcode::NEGI:
                operand_stack_.ref_top() = -operand_stack_.top();
                break;
            case Opcode::JMP: {
                const auto offset = read_const<std::int64_t>(instruction_pointer_);
                instruction_pointer_ += sizeof(std::int64_t) + offset;
                break;
            }
            case Opcode::JMP_TRUE: {
                const auto offset = read_const<std::int64_t>(instruction_pointer_);
                instruction_pointer_ += sizeof(std::int64_t);
                if (operand_stack_.pop() != 0)
                    instruction_pointer_ += offset;
                break;
            }
            case Opcode::JMP_FALSE: {
                const auto offset = read_const<std::int64_t>(instruction_pointer_);
                instruction_pointer_ += sizeof(std::int64_t);
                if (operand_stack_.pop() == 0)
                    instruction_pointer_ += offset;
                break;
            }
            case Opcode::CMP_EI: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a == b);
                break;
            }
            case Opcode::CMP_NEI: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a != b);
                break;
            }
            case Opcode::CMP_LU: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a < b);
                break;
            }
            case Opcode::CMP_GU: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a > b);
                break;
            }
            case Opcode::CMP_GEU: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a >= b);
                break;
            }
            case Opcode::CMP_LEU: {
                const std::uint64_t b = operand_stack_.pop();
                const std::uint64_t a = operand_stack_.pop();
                operand_stack_.push(a <= b);
                break;
            }
            case Opcode::CMP_LI: {
                const auto b = static_cast<std::int64_t>(operand_stack_.pop());
                const auto a = static_cast<std::int64_t>(operand_stack_.pop());
                operand_stack_.push(a < b);
                break;
            }
            case Opcode::CMP_GI: {
                const auto b = static_cast<std::int64_t>(operand_stack_.pop());
                const auto a = static_cast<std::int64_t>(operand_stack_.pop());
                operand_stack_.push(a > b);
                break;
            }
            case Opcode::CMP_LEI: {
                const auto b = static_cast<std::int64_t>(operand_stack_.pop());
                const auto a = static_cast<std::int64_t>(operand_stack_.pop());
                operand_stack_.push(a <= b);
                break;
            }
            case Opcode::CMP_GEI: {
                const auto b = static_cast<std::int64_t>(operand_stack_.pop());
                const auto a = static_cast<std::int64_t>(operand_stack_.pop());
                operand_stack_.push(a >= b);
                break;
            }
            case Opcode::CALL: {
                const auto offset = read_const<std::int64_t>(instruction_pointer_);
                instruction_pointer_ += sizeof(std::int64_t);
                call_stack_.push(instruction_pointer_);
                instruction_pointer_ += offset;
                break;
            }
            case Opcode::RET:
                instruction_pointer_ = call_stack_.pop();
                break;
            case Opcode::RESERVE:
                locals_.add_frame(read_const<std::uint64_t>(instruction_pointer_));
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            case Opcode::DEL_FRAME:
                locals_.remove_frame(read_const<std::uint64_t>(instruction_pointer_));
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            case Opcode::RESERVE_VAR:
                locals_.add_frame(operand_stack_.pop());
                break;
            case Opcode::DEREF_8: {
                const auto address = reinterpret_cast<std::uint8_t*>(operand_stack_.pop());
                operand_stack_.push(*address);
                break;
            }
            case Opcode::DEREF_16: {
                const auto address = reinterpret_cast<std::uint16_t*>(operand_stack_.pop());
                operand_stack_.push(*address);
                break;
            }
            case Opcode::DEREF_32: {
                const auto address = reinterpret_cast<std::uint32_t*>(operand_stack_.pop());
                operand_stack_.push(*address);
                break;
            }
            case Opcode::DEREF_64: {
                const auto address = reinterpret_cast<std::uint64_t*>(operand_stack_.pop());
                operand_stack_.push(*address);
                break;
            }
            case Opcode::DEREF_STORE_8: {
                const auto address = reinterpret_cast<std::uint8_t*>(operand_stack_.pop());
                *address = operand_stack_.pop();
                break;
            }
            case Opcode::DEREF_STORE_16: {
                const auto address = reinterpret_cast<std::uint16_t*>(operand_stack_.pop());
                *address = operand_stack_.pop();
                break;
            }
            case Opcode::DEREF_STORE_32: {
                const auto address = reinterpret_cast<std::uint32_t*>(operand_stack_.pop());
                *address = operand_stack_.pop();
                break;
            }
            case Opcode::DEREF_STORE_64: {
                const auto address = reinterpret_cast<std::uint64_t*>(operand_stack_.pop());
                *address = operand_stack_.pop();
                break;
            }
            case Opcode::PTR_FRAME: {
                const auto local_index = operand_stack_.pop();
                const auto address = &locals_.get_from_frame(local_index);
                operand_stack_.push(reinterpret_cast<std::uint64_t>(address));
                break;
            }
            case Opcode::PTR_FRAME_CONST: {
                const auto local_index = read_const<std::uint64_t>(instruction_pointer_);
                const auto address = &locals_.get_from_frame(local_index);
                operand_stack_.push(reinterpret_cast<std::uint64_t>(address));
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            }
            case Opcode::PTR_PROG: {
                const auto prog_index = operand_stack_.pop();
                const auto address = &locals_.get_from_begin(prog_index);
                operand_stack_.push(reinterpret_cast<std::uint64_t>(address));
                break;
            }
            case Opcode::PTR_PROG_CONST: {
                const auto prog_index = read_const<std::uint64_t>(instruction_pointer_);
                const auto address = &locals_.get_from_begin(prog_index);
                operand_stack_.push(reinterpret_cast<std::uint64_t>(address));
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            }
            case Opcode::INCI_FRAME: {
                std::uint64_t& frame_ref = locals_.get_from_frame(read_const<std::uint64_t>(instruction_pointer_));
                instruction_pointer_ += sizeof(std::uint64_t);
                const auto adder = read_const<std::uint64_t>(instruction_pointer_);
                frame_ref += adder;
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            }
            case Opcode::INCI_PROG: {
                std::uint64_t& prog_ref = locals_.get_from_begin(read_const<std::uint64_t>(instruction_pointer_));
                instruction_pointer_ += sizeof(std::uint64_t);
                const auto adder = read_const<std::uint64_t>(instruction_pointer_);
                prog_ref += adder;
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            }
            case Opcode::DECI_FRAME: {
                std::uint64_t& frame_ref = locals_.get_from_frame(read_const<std::uint64_t>(instruction_pointer_));
                instruction_pointer_ += sizeof(std::uint64_t);
                const auto subtracter = read_const<std::uint64_t>(instruction_pointer_);
                frame_ref -= subtracter;
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            }
            case Opcode::DECI_PROG: {
                std::uint64_t& prog_ref = locals_.get_from_begin(read_const<std::uint64_t>(instruction_pointer_));
                instruction_pointer_ += sizeof(std::uint64_t);
                const auto subtracter = read_const<std::uint64_t>(instruction_pointer_);
                prog_ref -= subtracter;
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            }
            case Opcode::ADDF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(std::bit_cast<std::uint64_t>(a + b));
                break;
            }
            case Opcode::SUBF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(std::bit_cast<std::uint64_t>(a - b));
                break;
            }
            case Opcode::DIVF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(std::bit_cast<std::uint64_t>(a / b));
                break;
            }
            case Opcode::MULF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(std::bit_cast<std::uint64_t>(a * b));
                break;
            }
            case Opcode::MODF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(std::bit_cast<std::uint64_t>(std::fmod(a, b)));
                break;
            }
            case Opcode::NEGF: {
                const auto n = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(std::bit_cast<std::uint64_t>(-n));
                break;
            }
            case Opcode::CMP_EF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(a == b);
                break;
            }
            case Opcode::CMP_NEF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(a != b);
                break;
            }
            case Opcode::CMP_LF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(a < b);
                break;
            }
            case Opcode::CMP_GF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(a > b);
                break;
            }
            case Opcode::CMP_GEF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(a >= b);
                break;
            }
            case Opcode::CMP_LEF: {
                const auto b = std::bit_cast<double>(operand_stack_.pop());
                const auto a = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(a <= b);
                break;
            }
            case Opcode::I2F: {
                const auto i = static_cast<std::int64_t>(operand_stack_.pop());
                operand_stack_.push(std::bit_cast<std::uint64_t>(static_cast<double>(i)));
                break;
            }
            case Opcode::F2I: {
                const auto f = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(static_cast<std::uint64_t>(static_cast<std::int64_t>(f)));
                break;
            }
            case Opcode::U2F: {
                const auto i = operand_stack_.pop();
                operand_stack_.push(std::bit_cast<std::uint64_t>(static_cast<double>(i)));
                break;
            }
            case Opcode::F2U: {
                const auto f = std::bit_cast<double>(operand_stack_.pop());
                operand_stack_.push(static_cast<std::uint64_t>(f));
                break;
            }
            case Opcode::AND: {
                const auto b = operand_stack_.pop();
                const auto a = operand_stack_.pop();
                operand_stack_.push(a & b);
                break;
            }
            case Opcode::OR: {
                const auto b = operand_stack_.pop();
                const auto a = operand_stack_.pop();
                operand_stack_.push(a | b);
                break;
            }
            case Opcode::XOR: {
                const auto b = operand_stack_.pop();
                const auto a = operand_stack_.pop();
                operand_stack_.push(a ^ b);
                break;
            }
            case Opcode::NOT: {
                const auto a = operand_stack_.pop();
                operand_stack_.push(~a);
                break;
            }
            case Opcode::SH_L: {
                const auto b = operand_stack_.pop();
                const auto a = operand_stack_.pop();
                operand_stack_.push(a << b);
                break;
            }
            case Opcode::SH_R: {
                const auto b = operand_stack_.pop();
                const auto a = operand_stack_.pop();
                operand_stack_.push(a >> b);
                break;
            }
            case Opcode::LNOT: {
                const auto a = operand_stack_.pop();
                operand_stack_.push(!a);
                break;
            }
            case Opcode::PTR_BC: {
                const auto offset = read_const<std::uint64_t>(instruction_pointer_);
                operand_stack_.push(reinterpret_cast<std::uint64_t>(program_byte_ + offset));
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            }
            case Opcode::NATIVE_CALL: {
                const auto fn_idx = read_const<std::uint64_t>(instruction_pointer_);
                native_call(fn_idx);
                instruction_pointer_ += sizeof(std::uint64_t);
                break;
            }
            case Opcode::HALT:
                return;
            default:
                status_ = ExitStatus::UNKNOWN_OPCODE;
                return;
        }
    }
}
}