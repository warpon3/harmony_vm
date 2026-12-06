#include <fstream>
#include <cstdint>
#include <cstdio>

#include "VM.h"

auto main(const int argc, char* argv[]) -> int {
    using namespace harmony;

    if (argc < 2) {
        std::fprintf(stderr, "Please put the file name of your program!\n");
        return static_cast<int>(ExitStatus::ARGUMENT_ERROR);
    }

    std::expected<VM, const char*> vm = VM::from_file(argv[1]);
    if (!vm.has_value()) {
        std::fprintf(stderr, "%s\n", vm.error());
        return static_cast<int>(ExitStatus::VM_OBJECT_ERROR);
    }

    if (const char* err = vm->construction_failed()) {
        std::fprintf(stderr, "%s\n", err);
        return static_cast<int>(ExitStatus::VM_OBJECT_ERROR);
    }

    vm->push_args(argc - 2, argv + 2);
    vm->run();

    auto exit_status = vm->get_status();
    switch (exit_status) {
        case ExitStatus::UNKNOWN_OPCODE: {
            const auto ip = vm->get_instruction_pointer() - 1;
            const std::uintptr_t fail_address_from_base = ip - vm->get_program_base();
            std::fprintf(stderr, "Unknown opcode %x at %lu\n", *ip, fail_address_from_base);
            break;
        }
        case ExitStatus::ERR:
            std::fprintf(stderr,"HarmonyVM has encountered an unknown error!\n");
            break;
        default:
            break;
    }

    std::printf("[INFO] Exited at %p, the program was %zx bytes\n", vm->get_instruction_pointer(), vm->bytecode_size());

    return static_cast<int>(exit_status);
}