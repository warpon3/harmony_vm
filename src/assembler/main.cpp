#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstring>
#include <cctype>
#include <unordered_map>

#include <harmony/Opcode.h>

/* ***** WARNING ! ! ! *****
 * THIS IS THE WORST CODE YOU WILL EVER SEE IN YOUR LIFE!
 * THIS ASSEMBLER IS HORRIBLE
 * I WAS IN A RUSH MAKING IT
 * I JUST WANTED TO MAKE IT SO I CAN TEST OUT THE VM
 * IT IS BEST FOR YOU TO NOT LOOK AT THIS
 * FOR THE SAFETY OF YOUR HOPE FOR HUMANITY
 *
 * SCROLL WITH CAUTION!
*/

template <typename T>
static auto append_to_bytecode(std::vector<std::uint8_t>& bytecode, const T value) -> void {
    const auto old_size = bytecode.size();
    bytecode.resize(old_size + sizeof(T));
    std::memcpy(bytecode.data() + old_size, &value, sizeof(T));
}

enum class InstrRequirement {
    INT, FLOAT, NONE, SIGNED,
    TWO_INT, TWO_FLOAT,
    INVALID
};

static auto requires_bytes(const std::string& opcode_str) -> int {
    if (
        opcode_str == "ADDI"            ||
        opcode_str == "ECHO_STACK"      ||
        opcode_str == "HALT"            ||
        opcode_str == "POP"             ||
        opcode_str == "DUP"             ||
        opcode_str == "SWAP"            ||
        opcode_str == "SUBI"            ||
        opcode_str == "MULI"            ||
        opcode_str == "DIVI"            ||
        opcode_str == "DIVU"            ||
        opcode_str == "MODI"            ||
        opcode_str == "MODU"            ||
        opcode_str == "NEGI"            ||
        opcode_str == "CMP_EI"          ||
        opcode_str == "CMP_NEI"         ||
        opcode_str == "CMP_LI"          ||
        opcode_str == "CMP_GI"          ||
        opcode_str == "CMP_GEI"         ||
        opcode_str == "CMP_LEI"         ||
        opcode_str == "RESERVE_VAR"     ||
        opcode_str == "DEREF_64"        ||
        opcode_str == "PTR_FRAME"       ||
        opcode_str == "PTR_PROG"        ||
        opcode_str == "RET"             ||
        opcode_str == "DEREF_STORE_64"  ||
        opcode_str == "CMP_LU"          ||
        opcode_str == "CMP_GU"          ||
        opcode_str == "CMP_GEU"         ||
        opcode_str == "CMP_LEU"         ||
        opcode_str == "DEREF_8"         ||
        opcode_str == "DEREF_16"        ||
        opcode_str == "DEREF_32"        ||
        opcode_str == "DEREF_STORE_8"   ||
        opcode_str == "DEREF_STORE_16"  ||
        opcode_str == "DEREF_STORE_32"  ||
        opcode_str == "ADDF"            ||
        opcode_str == "SUBF"            ||
        opcode_str == "DIVF"            ||
        opcode_str == "MULF"            ||
        opcode_str == "MODF"            ||
        opcode_str == "NEGF"            ||
        opcode_str == "ECHO_STACK_F"    ||
        opcode_str == "CMP_EF"          ||
        opcode_str == "CMP_NEF"         ||
        opcode_str == "CMP_LF"          ||
        opcode_str == "CMP_GF"          ||
        opcode_str == "CMP_GEF"         ||
        opcode_str == "CMP_LEF"         ||
        opcode_str == "I2F"             ||
        opcode_str == "F2I"             ||
        opcode_str == "U2F"             ||
        opcode_str == "F2U"             ||
        opcode_str == "AND"             ||
        opcode_str == "OR"              ||
        opcode_str == "XOR"             ||
        opcode_str == "NOT"             ||
        opcode_str == "SH_L"            ||
        opcode_str == "SH_R"            ||
        opcode_str == "LNOT"
        )
        return 0;
    if (
        opcode_str == "PUSH_CONST"      ||
        opcode_str == "LOAD_FRAME"      ||
        opcode_str == "LOAD_PROG"       ||
        opcode_str == "POP_AMOUNT"      ||
        opcode_str == "DUP_CONST"       ||
        opcode_str == "STORE_FRAME"     ||
        opcode_str == "STORE_PROG"      ||
        opcode_str == "RESERVE"         ||
        opcode_str == "CALL"            ||
        opcode_str == "JMP"             ||
        opcode_str == "JMP_TRUE"        ||
        opcode_str == "JMP_FALSE"       ||
        opcode_str == "DEL_FRAME"       ||
        opcode_str == "PTR_FRAME_CONST" ||
        opcode_str == "PTR_PROG_CONST"  ||
        opcode_str == "PUSH_CONST_F"    ||
        opcode_str == "PTR_BC"          ||
        opcode_str == "NATIVE_CALL"
        )
        return sizeof(std::uint64_t);

    if (
        opcode_str == "INCI_FRAME"  ||
        opcode_str == "INCI_PROG"   ||
        opcode_str == "DECI_FRAME"  ||
        opcode_str == "DECI_PROG"
        ) {
        constexpr int TWO_BYTES = sizeof(std::uint64_t) * 2;
        return TWO_BYTES;
    }

    return 0;
}

static auto opcode_appender(std::vector<std::uint8_t>& bytecode, const std::string& opcode_str) -> InstrRequirement {
    using harmony::Opcode;

    if (opcode_str == "PUSH_CONST") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::PUSH_CONST));
        return InstrRequirement::INT;
    }
    if (opcode_str == "PUSH_CONST_F") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::PUSH_CONST));
        return InstrRequirement::FLOAT;
    }
    if (opcode_str == "ADDI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::ADDI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "ECHO_STACK") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::ECHO_STACK));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "HALT") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::HALT));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "LOAD_FRAME") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::LOAD_FRAME));
        return InstrRequirement::INT;
    }
    if (opcode_str == "LOAD_PROG") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::LOAD_PROG));
        return InstrRequirement::INT;
    }
    if (opcode_str == "POP") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::POP));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "POP_AMOUNT") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::POP_AMOUNT));
        return InstrRequirement::INT;
    }
    if (opcode_str == "DUP") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DUP));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DUP_CONST") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DUP_CONST));
        return InstrRequirement::INT;
    }
    if (opcode_str == "SWAP") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::SWAP));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "STORE_FRAME") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::STORE_FRAME));
        return InstrRequirement::INT;
    }
    if (opcode_str == "STORE_PROG") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::STORE_PROG));
        return InstrRequirement::INT;
    }
    if (opcode_str == "SUBI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::SUBI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "MULI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::MULI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DIVI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DIVI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DIVU") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DIVU));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "MODI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::MODI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "MODU") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::MODU));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "NEGI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::NEGI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_EI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_EI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_NEI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_NEI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_LI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_LI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_GI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_GI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_GEI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_GEI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_LEI") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_LEI));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "RESERVE") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::RESERVE));
        return InstrRequirement::INT;
    }
    if (opcode_str == "RESERVE_VAR") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::RESERVE_VAR));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DEREF_64") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DEREF_64));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "PTR_FRAME") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::PTR_FRAME));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "PTR_PROG") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::PTR_PROG));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "RET") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::RET));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DEREF_STORE_64") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DEREF_STORE_64));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "INCI_FRAME") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::INCI_FRAME));
        return InstrRequirement::TWO_INT;
    }
    if (opcode_str == "INCI_PROG") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::INCI_PROG));
        return InstrRequirement::TWO_INT;
    }
    if (opcode_str == "DECI_FRAME") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DECI_FRAME));
        return InstrRequirement::TWO_INT;
    }
    if (opcode_str == "DECI_PROG") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DECI_PROG));
        return InstrRequirement::TWO_INT;
    }
    if (opcode_str == "DEL_FRAME") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DEL_FRAME));
        return InstrRequirement::INT;
    }
    if (opcode_str == "CMP_LU") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_LU));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_GU") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_GU));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_LEU") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_LEU));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_GEU") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_GEU));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DEREF_8") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DEREF_8));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DEREF_16") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DEREF_16));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DEREF_32") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DEREF_32));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DEREF_STORE_8") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DEREF_STORE_8));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DEREF_STORE_16") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DEREF_STORE_16));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DEREF_STORE_32") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DEREF_STORE_32));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "PTR_FRAME_CONST") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::PTR_FRAME_CONST));
        return InstrRequirement::INT;
    }
    if (opcode_str == "PTR_PROG_CONST") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::PTR_PROG_CONST));
        return InstrRequirement::INT;
    }
    if (opcode_str == "ADDF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::ADDF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "SUBF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::SUBF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "DIVF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::DIVF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "MULF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::MULF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "MODF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::MODF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "NEGF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::NEGF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "ECHO_STACK_F") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::ECHO_STACK_F));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_EF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_EF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_NEF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_NEF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_LF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_LF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_GF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_GF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_GEF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_GEF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "CMP_LEF") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CMP_LEF));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "I2F") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::I2F));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "F2I") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::F2I));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "U2F") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::U2F));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "F2U") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::F2U));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "AND") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::AND));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "OR") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::OR));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "XOR") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::XOR));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "NOT") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::NOT));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "SH_L") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::SH_L));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "SH_R") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::SH_R));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "LNOT") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::LNOT));
        return InstrRequirement::NONE;
    }
    if (opcode_str == "NATIVE_CALL") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::NATIVE_CALL));
        return InstrRequirement::INT;
    }
    return InstrRequirement::NONE;
}

auto data_size(const std::string& op, const std::string& line) -> std::size_t {
    if (op == ".u8") return sizeof(std::uint8_t);
    if (op == ".u16") return sizeof(std::uint16_t);
    if (op == ".u32") return sizeof(std::uint32_t);
    if (op == ".u64") return sizeof(std::uint64_t);
    if (op == ".i8") return sizeof(std::int8_t);
    if (op == ".ascii") return line.rfind("\"") - line.find("\"") - 1;
    return 0;
}

static auto label_mapper(std::string& source) -> std::unordered_map<std::string, int> {
    std::unordered_map<std::string, int> labels;

    std::size_t i = 0, bytes = 0;
    while (i < source.length()) {
        while (std::isspace(source[i]))
            ++i;

        if (i >= source.length())
            break;

        auto line = source.substr(i, source.find('\n', i + 1) - i);
        auto opcode_str = line.substr(0, line.find(' '));

        if (opcode_str[0] == '.') {
            bytes += data_size(opcode_str, line);
            i += line.length();
            continue;
        }

        if (opcode_str == "LABEL") {
            labels.emplace(line.substr(line.find(' ') + 1), bytes);
            source = source.erase(i, line.length());
            continue;
        }
        if (opcode_str == "LABEL_VAL") {
            bytes += 1 + sizeof(std::uint64_t);
            i += line.length();
            continue;
        }

        bytes += 1 + requires_bytes(opcode_str);

        i += line.length();
    }

    return labels;
}

auto add_jump(std::vector<uint8_t>& bytecode, const std::string& opcode_str) -> InstrRequirement {
    using harmony::Opcode;

    if (opcode_str == "JMP") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::JMP));
        return InstrRequirement::SIGNED;
    }
    if (opcode_str == "JMP_TRUE") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::JMP_TRUE));
        return InstrRequirement::SIGNED;
    }
    if (opcode_str == "JMP_FALSE") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::JMP_FALSE));
        return InstrRequirement::SIGNED;
    }
    if (opcode_str == "CALL") {
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(Opcode::CALL));
        return InstrRequirement::SIGNED;
    }

    return InstrRequirement::INVALID;
}

auto add_data(std::vector<uint8_t>& bytecode, const std::string& line, const std::string& opcode_str) -> std::size_t {
    if (opcode_str == ".ascii") {
        std::size_t str_begin = line.find('\"') + 1;
        std::size_t str_end = line.rfind('\"');
        std::string value_str = line.substr(str_begin, str_end - str_begin);
        for (char c : value_str)
            append_to_bytecode(bytecode, static_cast<std::uint8_t>(c));
        return value_str.size();
    }
    if (opcode_str == ".i8") {
        auto value_str = line.substr(line.find(' ') + 1);
        append_to_bytecode(bytecode, static_cast<std::int8_t>(std::stoi(value_str)));
        return sizeof(std::int8_t);
    }
    if (opcode_str == ".u8") {
        auto value_str = line.substr(line.find(' ') + 1);
        append_to_bytecode(bytecode, static_cast<std::uint8_t>(std::stoi(value_str)));
        return sizeof(std::uint8_t);
    }
    if (opcode_str == ".u16") {
        auto value_str = line.substr(line.find(' ') + 1);
        append_to_bytecode(bytecode, static_cast<std::uint16_t>(std::stoi(value_str)));
        return sizeof(std::uint16_t);
    }
    if (opcode_str == ".u32") {
        auto value_str = line.substr(line.find(' ') + 1);
        append_to_bytecode(bytecode, static_cast<std::uint32_t>(std::stoi(value_str)));
        return sizeof(std::uint32_t);
    }
    if (opcode_str == ".u64") {
        auto value_str = line.substr(line.find(' ') + 1);
        append_to_bytecode(bytecode, static_cast<std::uint64_t>(std::stoull(value_str)));
        return sizeof(std::uint64_t);
    }

    return 0;
}

static auto assemble(const std::string& source, std::unordered_map<std::string, int>& labels) -> std::vector<std::uint8_t> {
    std::vector<std::uint8_t> bytecode;
    std::size_t i = 0, bytes = 0;

    while (i < source.size()) {
        while (std::isspace(source[i]))
            ++i;

        if (i >= source.size())
            break;

        auto line = source.substr(i, source.find('\n', i + 1) - i);
        auto opcode_str = line.substr(0, line.find(' '));

        std::size_t try_data = add_data(bytecode, line, opcode_str);
        if (try_data) {
            bytes += try_data;
            i += line.length();
            continue;
        }
        const std::uint64_t base = labels.at("program");
        if (opcode_str == "LABEL_VAL") {
            const auto name = line.substr(line.find(' ') + 1);
            append_to_bytecode(bytecode, static_cast<std::uint8_t>(harmony::Opcode::PUSH_CONST));
            append_to_bytecode(bytecode, labels.at(name) - base);
            bytes += 1 + sizeof(std::uint64_t);
            i += line.length();
            continue;
        }

        if (opcode_str == "PTR_BC") {
            const auto name = line.substr(line.find(' ') + 1);
            append_to_bytecode(bytecode, static_cast<std::uint8_t>(harmony::Opcode::PTR_BC));
            append_to_bytecode(bytecode, labels.at(name) - base);
            bytes += 1 + sizeof(std::uint64_t);
            i += line.length();
            continue;
        }

        auto jmp = add_jump(bytecode, opcode_str);
        bool is_jump = true;
        switch (jmp) {
            case InstrRequirement::SIGNED: {
                std::size_t j = line.find(' ');
                auto value_str = line.substr(j + 1);
                append_to_bytecode<std::int64_t>(bytecode, static_cast<std::int64_t>(labels.at(value_str)) - (bytes + 1 + sizeof(std::int64_t)));
                break;
            }
            case InstrRequirement::NONE:
                break;
            default:
                is_jump = false;
                break;
        }

        if (!is_jump) {
            auto needs_operand = opcode_appender(bytecode, opcode_str);
            if (needs_operand != InstrRequirement::NONE) {
                std::size_t j = line.find(' ');
                auto value_str = line.substr(j + 1);

                std::uint64_t value;
                if (needs_operand == InstrRequirement::INT)
                    value = std::stoll(value_str);
                else if (needs_operand == InstrRequirement::TWO_INT) {
                    const auto comma_location = value_str.find(',');
                    const auto first_value_str = value_str.substr(0, comma_location);
                    const auto first_value = std::stoll(first_value_str);
                    append_to_bytecode(bytecode, static_cast<std::uint64_t>(first_value));
                    value = std::stoll(value_str.substr(comma_location + 1));
                }
                else
                    value = std::bit_cast<std::uint64_t>(std::stod(value_str));

                append_to_bytecode(bytecode, value);
            }
        }

        bytes += 1 + requires_bytes(opcode_str);

        i += line.length();
    }

    return bytecode;
}

auto main(int argc, char* argv[]) -> int {
    if (argc < 2) {
        std::cerr << "Not enough arguments!\n";
        return 1;
    }

    std::ifstream ifs(argv[1]);
    if (!ifs.is_open()) {
        std::cerr << "Cannot open file!\n";
        return 2;
    }

    std::string filename;
    if (argc < 3)
        filename = "a.hrmn";
    else
        filename = argv[2];

    std::ofstream ofs(filename, std::ios::binary);
    if (!ofs.is_open()) {
        std::cerr << "Cannot create file " << filename << "!\n";
        return 3;
    }

    std::string line;
    std::string source;
    while (std::getline(ifs, line))
        source += line + '\n';

    ifs.close();

    auto labels = label_mapper(source);
    auto bytecode = assemble(source, labels);

    const std::uint64_t entry = labels["start"] - labels["program"];

    ofs.write(reinterpret_cast<const char*>(&entry), sizeof(entry));
    ofs.write(reinterpret_cast<const std::ostream::char_type *>(bytecode.data()), bytecode.size());
    ofs.close();
}