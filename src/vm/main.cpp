#include <fstream>
#include <iostream>
#include <cstdint>

#include "VM.h"

auto main(int argc, char* argv[]) -> int {
    using namespace harmony;

    if (argc < 2) {
        std::cerr << "Please put the file name of your program!\n";
        return static_cast<int>(ExitStatus::ARGUMENT_ERROR);
    }

    try {
        auto vm = VM::from_file(argv[1]);
        vm.run();

        auto exit_status = vm.get_status();
        switch (exit_status) {
            case ExitStatus::UNKNOWN_OPCODE: {
                const std::uintptr_t fail_address_from_base = vm.get_instruction_pointer() - vm.get_program_base() - 1;
                std::cerr << "HarmonyVM has encountered an unknown opcode 0x" << std::hex << static_cast<unsigned>(vm.get_instruction_pointer()[-1])
                          << " at 0x" << fail_address_from_base << std::dec << '\n';
                break;
            }
            case ExitStatus::ERR:
                std::cerr << "HarmonyVM has encountered an unknown error!\n";
                break;
            default:
                break;
        }

        std::cout << "Exited at " << vm.get_program_counter() << " bytes!\n"
                     "The bytecode was " << vm.bytecode_size() << " bytes \n";

        return static_cast<int>(exit_status);
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
    }

    return static_cast<int>(ExitStatus::VM_OBJECT_ERROR);
}