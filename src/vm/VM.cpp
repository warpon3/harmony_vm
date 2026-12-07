#include <cstdint>
#include <cmath>
#include <fstream>
#include <string_view>
#include <vector>
#include <memory>
#include <dlfcn.h>
#include <cstring>
#include <cstdio>
#include <expected>
#include <filesystem>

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
            [[ ret c || adjustment ]] : u8 (didn't think a lot about this one)
            [[ -||- ]]
    [[ program ]]
    */
    struct ParsedHeader {
        std::vector<NativeFunction> natives{};
        std::size_t header_bytecode_size{};
    };

    auto import_natives(const std::vector<std::uint8_t>& bytecode) -> ParsedHeader {
        const std::uint8_t* header_it = bytecode.data() + sizeof(std::uint64_t); // from entry
        const auto fn_count = utilities::read_const<std::uint32_t>(header_it);
        header_it += sizeof(std::uint32_t);

        ParsedHeader parsed_header;
        parsed_header.natives.reserve(fn_count);

        const std::size_t lib_count = *header_it++;
        for (std::size_t lib_idx = 0; lib_idx < lib_count; ++lib_idx) {
            const auto lib_name = std::filesystem::canonical(reinterpret_cast<const char*>(header_it));
            void* library = dlopen(lib_name.c_str(), RTLD_LAZY);

            if (!library) {
                std::fprintf(stderr, "[CRITICAL] Error loading %s: %s\n", reinterpret_cast<const char*>(header_it), dlerror());
                std::exit(static_cast<int>(ExitStatus::LIBRARY_ERROR));
            }
    
            header_it += std::strlen(reinterpret_cast<const char*>(header_it)) + 1;

            const std::size_t lib_fn_count = utilities::read_const<std::uint16_t>(header_it);
            header_it += sizeof(std::uint16_t);

            for (std::size_t fn_idx = 0; fn_idx < lib_fn_count; ++fn_idx) {
                NativeFunction fn{};

                fn.function_ptr = reinterpret_cast<void(*)(std::uint64_t*)>(dlsym(library, reinterpret_cast<const char*>(header_it)));

                if (!fn.function_ptr) {
                    std::fprintf(stderr, "[CRITICAL] Error loading function %s: %s\n",
                        reinterpret_cast<const char*>(header_it), dlerror());
                    std::exit(static_cast<int>(ExitStatus::LIBRARY_ERROR));
                }

                header_it += std::strlen(reinterpret_cast<const char*>(header_it)) + 1;

                fn.argc = *header_it++;

                // NOLINTNEXTLINE(bugprone-signed-char-misuse,cert-str34-c)
                fn.adjustment = static_cast<std::int64_t>(static_cast<std::int8_t>(*header_it++));

                parsed_header.natives.emplace_back(fn);
            }
        }

        parsed_header.header_bytecode_size = header_it - bytecode.data();

        return parsed_header;
    }
}

VM::VM(std::vector<std::uint8_t> bytecode) noexcept
    : bytecode_{std::move(bytecode)} {
    using namespace utilities;

    auto [natives, header_size] = import_natives(bytecode_);

    natives_ = std::move(natives);

    const auto entry = read_const<std::uint64_t>(bytecode_.data());
    if (entry > bytecode_.size() - header_size) {
        error_ = "The entry point defined in the segment goes past the program!";
        return;
    }

    program_byte_ = bytecode_.data() + header_size;
    instruction_pointer_ = program_byte_ + entry;
}

auto VM::from_file(const std::string_view path) noexcept -> std::expected<VM, const char*> {
    std::ifstream bytecode_file(path.data(), std::ios::binary | std::ios::ate);
    if (!bytecode_file.is_open())
        return std::unexpected("Could not open file!");

    const std::streamsize file_size = bytecode_file.tellg();

    if (file_size < 0)
        return std::unexpected("Could not determine filesize! (file_size < 0)");

    bytecode_file.seekg(0, std::ios::beg);

    std::vector<std::uint8_t> bytecode(file_size);

    bytecode_file.read(reinterpret_cast<std::istream::char_type*>(bytecode.data()), file_size);

    return std::expected<VM, const char*>{std::in_place, std::move(bytecode)};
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

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#endif

auto VM::run() -> void {
    /* TODO: Make this goto dispatch
     * it is just horrible
     */

    using namespace utilities;

    static void* dispatch_table[256] = {
        &&push_const, &&load_frame, &&load_prog, &&pop, &&pop_amount, &&dup, &&dup_const, &&swap, &&store_frame, &&store_prog,
        &&addi, &&subi, &&muli, &&divi, &&divu, &&modi, &&modu, &&addf, &&subf, &&divf, &&mulf, &&modf, &&negi, &&negf, &&jmp,
        &&jmp_true, &&jmp_false, &&cmp_ei, &&cmp_nei, &&cmp_lu, &&cmp_gu, &&cmp_geu, &&cmp_leu, &&cmp_li, &&cmp_gi, &&cmp_gei,
        &&cmp_lei, &&lnot, &&cmp_ef, &&cmp_nef, &&cmp_lf, &&cmp_gf, &&cmp_gef, &&cmp_lef, &&i2f, &&f2i, &&u2f, &&f2u, &&and_op,
        &&or_op, &&xor_op, &&not_op, &&sh_l, &&sh_r, &&call, &&ret, &&reserve, &&del_frame, &&reserve_var, &&deref_8, &&deref_16,
        &&deref_32, &&deref_64, &&deref_store_8, &&deref_store_16, &&deref_store_32, &&deref_store_64, &&ptr_frame, &&ptr_frame_const,
        &&ptr_prog, &&ptr_prog_const, &&ptr_bc, &&echo_stack, &&echo_stack_f, &&inci_frame, &&inci_prog, &&deci_frame, &&deci_prog,
        &&native_call_op, &&halt
    };

    for (auto i = static_cast<std::size_t>(Opcode::COUNT); i < 256; ++i)
        dispatch_table[i] = &&invalid_op;

    std::uint8_t* ip = instruction_pointer_;

#define DISPATCH() goto *dispatch_table[*ip++]

    DISPATCH();

    push_const:
    operand_stack_.push(read_const<std::uint64_t>(ip));
    ip += sizeof(std::uint64_t);
    DISPATCH();

    load_frame:
    operand_stack_.push(locals_.get_from_frame(read_const<std::int64_t>(ip)));
    ip += sizeof(std::uint64_t);
    DISPATCH();

    load_prog:
    operand_stack_.push(locals_.get_from_begin(read_const<std::int64_t>(ip)));
    ip += sizeof(std::uint64_t);
    DISPATCH();

    pop:
    operand_stack_.pop();
    DISPATCH();

    pop_amount:
    operand_stack_.pop_amount(read_const<std::uint64_t>(ip));
    ip += sizeof(std::uint64_t);
    DISPATCH();

    dup:
    operand_stack_.push(operand_stack_.top());
    DISPATCH();

    dup_const:
    operand_stack_.push_beneath(read_const<std::uint64_t>(ip), operand_stack_.top());
    ip += sizeof(std::uint64_t);
    DISPATCH();

    swap:
    operand_stack_.swap_top();
    DISPATCH();

    store_frame:
    locals_.get_from_frame(read_const<std::int64_t>(ip)) = operand_stack_.pop();
    ip += sizeof(std::uint64_t);
    DISPATCH();

    store_prog:
    locals_.get_from_begin(read_const<std::int64_t>(ip)) = operand_stack_.pop();
    ip += sizeof(std::uint64_t);
    DISPATCH();

    addi: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a + b);
        DISPATCH();
    }

    subi: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a - b);
        DISPATCH();
    }

    muli: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a * b);
        DISPATCH();
    }

    divi: {
        const auto b = static_cast<std::int64_t>(operand_stack_.pop());
        const auto a = static_cast<std::int64_t>(operand_stack_.pop());
        operand_stack_.push(a / b);
        DISPATCH();
    }

    divu: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a / b);
        DISPATCH();
    }

    modi: {
        const auto b = static_cast<std::int64_t>(operand_stack_.pop());
        const auto a = static_cast<std::int64_t>(operand_stack_.pop());
        operand_stack_.push(a % b);
        DISPATCH();
    }

    modu: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a % b);
        DISPATCH();
    }

    addf: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(std::bit_cast<std::uint64_t>(a + b));
        DISPATCH();
    }

    subf: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(std::bit_cast<std::uint64_t>(a - b));
        DISPATCH();
    }

    divf: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(std::bit_cast<std::uint64_t>(a / b));
        DISPATCH();
    }

    mulf: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(std::bit_cast<std::uint64_t>(a * b));
        DISPATCH();
    }

    modf: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(std::bit_cast<std::uint64_t>(std::fmod(a, b)));
        DISPATCH();
    }

    negi:
    operand_stack_.ref_top() = -operand_stack_.top();
    DISPATCH();

    negf: {
        const auto n = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(std::bit_cast<std::uint64_t>(-n));
        DISPATCH();
    }

    jmp: {
        const auto offset = read_const<std::int64_t>(ip);
        ip += static_cast<std::int64_t>(sizeof(std::int64_t)) + offset;
        DISPATCH();
    }

    jmp_true: {
        const auto offset = read_const<std::int64_t>(ip);
        ip += sizeof(std::int64_t);
        if (operand_stack_.pop() != 0)
            ip += offset;
        DISPATCH();
    }

    jmp_false: {
        const auto offset = read_const<std::int64_t>(ip);
        ip += sizeof(std::int64_t);
        if (operand_stack_.pop() == 0)
            ip += offset;
        DISPATCH();
    }

    cmp_ei: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a == b);
        DISPATCH();
    }

    cmp_nei: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a != b);
        DISPATCH();
    }

    cmp_lu: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a < b);
        DISPATCH();
    }

    cmp_gu: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a > b);
        DISPATCH();
    }

    cmp_geu: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a >= b);
        DISPATCH();
    }

    cmp_leu: {
        const std::uint64_t b = operand_stack_.pop();
        const std::uint64_t a = operand_stack_.pop();
        operand_stack_.push(a <= b);
        DISPATCH();
    }

    cmp_li: {
        const auto b = static_cast<std::int64_t>(operand_stack_.pop());
        const auto a = static_cast<std::int64_t>(operand_stack_.pop());
        operand_stack_.push(a < b);
        DISPATCH();
    }

    cmp_gi: {
        const auto b = static_cast<std::int64_t>(operand_stack_.pop());
        const auto a = static_cast<std::int64_t>(operand_stack_.pop());
        operand_stack_.push(a > b);
        DISPATCH();
    }

    cmp_gei: {
        const auto b = static_cast<std::int64_t>(operand_stack_.pop());
        const auto a = static_cast<std::int64_t>(operand_stack_.pop());
        operand_stack_.push(a >= b);
        DISPATCH();
    }

    cmp_lei: {
        const auto b = static_cast<std::int64_t>(operand_stack_.pop());
        const auto a = static_cast<std::int64_t>(operand_stack_.pop());
        operand_stack_.push(a <= b);
        DISPATCH();
    }

    lnot: {
        const auto a = operand_stack_.pop();
        operand_stack_.push(!a);
        DISPATCH();
    }

    cmp_ef: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(a == b);
        DISPATCH();
    }

    cmp_nef: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(a != b);
        DISPATCH();
    }

    cmp_lf: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(a < b);
        DISPATCH();
    }

    cmp_gf: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(a > b);
        DISPATCH();
    }

    cmp_gef: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(a >= b);
        DISPATCH();
    }

    cmp_lef: {
        const auto b = std::bit_cast<double>(operand_stack_.pop());
        const auto a = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(a <= b);
        DISPATCH();
    }

    i2f: {
        const auto i = static_cast<std::int64_t>(operand_stack_.pop());
        operand_stack_.push(std::bit_cast<std::uint64_t>(static_cast<double>(i)));
        DISPATCH();
    }

    f2i: {
        const auto f = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(static_cast<std::uint64_t>(static_cast<std::int64_t>(f)));
        DISPATCH();
    }

    u2f: {
        const auto i = operand_stack_.pop();
        operand_stack_.push(std::bit_cast<std::uint64_t>(static_cast<double>(i)));
        DISPATCH();
    }

    f2u: {
        const auto f = std::bit_cast<double>(operand_stack_.pop());
        operand_stack_.push(static_cast<std::uint64_t>(f));
        DISPATCH();
    }

    and_op: {
        const auto b = operand_stack_.pop();
        const auto a = operand_stack_.pop();
        operand_stack_.push(a & b);
        DISPATCH();
    }

    or_op: {
        const auto b = operand_stack_.pop();
        const auto a = operand_stack_.pop();
        operand_stack_.push(a | b);
        DISPATCH();
    }

    xor_op: {
        const auto b = operand_stack_.pop();
        const auto a = operand_stack_.pop();
        operand_stack_.push(a ^ b);
        DISPATCH();
    }

    not_op: {
        const auto a = operand_stack_.pop();
        operand_stack_.push(~a);
        DISPATCH();
    }

    sh_l: {
        const auto b = operand_stack_.pop();
        const auto a = operand_stack_.pop();
        operand_stack_.push(a << b);
        DISPATCH();
    }

    sh_r: {
        const auto b = operand_stack_.pop();
        const auto a = operand_stack_.pop();
        operand_stack_.push(a >> b);
        DISPATCH();
    }

    call: {
        const auto offset = read_const<std::int64_t>(ip);
        ip += sizeof(std::int64_t);
        call_stack_.push(ip);
        ip += offset;
        DISPATCH();
    }

    ret:
    ip = call_stack_.pop();
    DISPATCH();

    reserve:
    locals_.add_frame(read_const<std::int64_t>(ip));
    ip += sizeof(std::uint64_t);
    DISPATCH();

    del_frame:
    locals_.remove_frame(read_const<std::int64_t>(ip));
    ip += sizeof(std::uint64_t);
    DISPATCH();

    reserve_var:
    locals_.add_frame(static_cast<std::int64_t>(operand_stack_.pop()));
    DISPATCH();

    deref_8: {
        const auto address = reinterpret_cast<std::uint8_t*>(operand_stack_.pop());
        operand_stack_.push(*address);
        DISPATCH();
    }

    deref_16: {
        const auto address = reinterpret_cast<std::uint16_t*>(operand_stack_.pop());
        operand_stack_.push(*address);
        DISPATCH();
    }

    deref_32: {
        const auto address = reinterpret_cast<std::uint32_t*>(operand_stack_.pop());
        operand_stack_.push(*address);
        DISPATCH();
    }

    deref_64: {
        const auto address = reinterpret_cast<std::uint64_t*>(operand_stack_.pop());
        operand_stack_.push(*address);
        DISPATCH();
    }

    deref_store_8: {
        const auto address = reinterpret_cast<std::uint8_t*>(operand_stack_.pop());
        *address = operand_stack_.pop();
        DISPATCH();
    }

    deref_store_16: {
        const auto address = reinterpret_cast<std::uint16_t*>(operand_stack_.pop());
        *address = operand_stack_.pop();
        DISPATCH();
    }

    deref_store_32: {
        const auto address = reinterpret_cast<std::uint32_t*>(operand_stack_.pop());
        *address = operand_stack_.pop();
        DISPATCH();
    }

    deref_store_64: {
        const auto address = reinterpret_cast<std::uint64_t*>(operand_stack_.pop());
        *address = operand_stack_.pop();
        DISPATCH();
    }

    ptr_frame: {
        const auto local_index = operand_stack_.pop();
        const auto address = &locals_.get_from_frame(static_cast<std::int64_t>(local_index));
        operand_stack_.push(reinterpret_cast<std::uint64_t>(address));
        DISPATCH();
    }

    ptr_frame_const: {
        const auto local_index = read_const<std::uint64_t>(ip);
        const auto address = &locals_.get_from_frame(static_cast<std::int64_t>(local_index));
        operand_stack_.push(reinterpret_cast<std::uint64_t>(address));
        ip += sizeof(std::uint64_t);
        DISPATCH();
    }

    ptr_prog: {
        const auto prog_index = operand_stack_.pop();
        const auto address = &locals_.get_from_begin(static_cast<std::int64_t>(prog_index));
        operand_stack_.push(reinterpret_cast<std::uint64_t>(address));
        DISPATCH();
    }

    ptr_prog_const: {
        const auto prog_index = read_const<std::uint64_t>(ip);
        const auto address = &locals_.get_from_begin(static_cast<std::int64_t>(prog_index));
        operand_stack_.push(reinterpret_cast<std::uint64_t>(address));
        ip += sizeof(std::uint64_t);
        DISPATCH();
    }

    ptr_bc: {
        const auto offset = read_const<std::uint64_t>(ip);
        operand_stack_.push(reinterpret_cast<std::uint64_t>(program_byte_ + offset));
        ip += sizeof(std::uint64_t);
        DISPATCH();
    }

    // TODO: remove unused includes after this optimization
    echo_stack: {
        std::size_t counter = 0;
        for (const auto operand : operand_stack_)
            std::printf("Operand %lu = %lu", counter++, operand);
        DISPATCH();
    }

    echo_stack_f: {
        std::size_t counter = 0;
        for (const auto operand : operand_stack_)
            std::printf("Operand %lu = %f", counter++, std::bit_cast<double>(operand));
        DISPATCH();
    }

    inci_frame: {
        std::uint64_t& frame_ref = locals_.get_from_frame(read_const<std::int64_t>(ip));
        ip += sizeof(std::uint64_t);
        const auto adder = read_const<std::uint64_t>(ip);
        frame_ref += adder;
        ip += sizeof(std::uint64_t);
        DISPATCH();
    }

    inci_prog: {
        std::uint64_t& prog_ref = locals_.get_from_begin(read_const<std::int64_t>(ip));
        ip += sizeof(std::uint64_t);
        const auto adder = read_const<std::uint64_t>(ip);
        prog_ref += adder;
        ip += sizeof(std::uint64_t);
        DISPATCH();
    }

    deci_frame: {
        std::uint64_t& frame_ref = locals_.get_from_frame(read_const<std::int64_t>(ip));
        ip += sizeof(std::uint64_t);
        const auto subtracter = read_const<std::uint64_t>(ip);
        frame_ref -= subtracter;
        ip += sizeof(std::uint64_t);
        DISPATCH();
    }

    deci_prog: {
        std::uint64_t& prog_ref = locals_.get_from_begin(read_const<std::int64_t>(ip));
        ip += sizeof(std::uint64_t);
        const auto subtracter = read_const<std::uint64_t>(ip);
        prog_ref -= subtracter;
        ip += sizeof(std::uint64_t);
        DISPATCH();
    }

    native_call_op: {
        const auto fn_idx = read_const<std::uint64_t>(ip);
        native_call(fn_idx);
        ip += sizeof(std::uint64_t);
        DISPATCH();
    }

    halt:
    return;

    invalid_op:
    status_ = ExitStatus::UNKNOWN_OPCODE;
}

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

auto VM::push_args(const std::size_t argc, char** argv) -> void {
    operand_stack_.push(reinterpret_cast<std::uint64_t>(argv));
    operand_stack_.push(argc);
}
}