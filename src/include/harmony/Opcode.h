#pragma once

#include <cstdint>

namespace harmony {
enum class Opcode : std::uint8_t {
    PUSH_CONST,  // Push a constant value of any type from bytecode
    LOAD_FRAME,  // Push a value from frame index onto op stack
    LOAD_PROG,   // Push a value from the index of the LocalStore of the whole program itself onto op stack
    POP,         // Pop the top of the op stack directly
    POP_AMOUNT,  // Pop a larger amount from operand stack
    DUP,         // Duplicate top of the op stack to the op stack
    DUP_CONST,   // Inserts element beneath const operand
    SWAP,        // Swaps 2 top elements of op stack
    STORE_FRAME, // Pop value from top of op stack to a local indexed from frame
    STORE_PROG,  // Pop value from top of op stack to a local indexed from program itself
    ADDI,        // Add 2 integers from top of stack, pop them, and push new value
    SUBI,        // Subtract ...
    MULI,        // Multiply signed..
    DIVI,        // Divide signed...
    DIVU,        // Divide unsigned...
    MODI,        // Moduo signed...
    MODU,        // Moduo unsigned...
    ADDF,        // Add 64-bit floating points
    SUBF,        // Sub f64
    DIVF,        // Div f64
    MULF,        // Mul f64
    MODF,        // Mod f64
    NEGI,        // Negate int
    NEGF,        // Negate float

    JMP,         // Unconditional jump
    JMP_TRUE,    // Jump if top of the stack is 1
    JMP_FALSE,   // Jump if top of the stack is 0
    CMP_EI,       // Compare equals (all of these push 1 or 0)
    CMP_NEI,      // Not equals
    CMP_LU,       // Less
    CMP_GU,       // Greater
    CMP_GEU,      // Greater equals
    CMP_LEU,      // Less equals
    CMP_LI,
    CMP_GI,
    CMP_GEI,
    CMP_LEI,
    LNOT,

    // Jumps to address on op stack
    //JMP_VAR,
    //JMP_TRUE_VAR,
    //JMP_FALSE_VAR,

    // float versions
    CMP_EF,
    CMP_NEF,
    CMP_LF,
    CMP_GF,
    CMP_GEF,
    CMP_LEF,

    // Conversion
    I2F, // int to f64
    F2I, // f64 to int
    U2F,
    F2U,

    // BITWISE
    AND,
    OR,
    XOR,
    NOT,
    SH_L,
    SH_R,

    // Functions
    CALL,    // Call from stack (takes program counter of vm program)
    RET,     // Return
    RESERVE, // Reserve frame (takes int)
    DEL_FRAME,

    //CALL_VAR,
    RESERVE_VAR,
    //DEL_FRAME_VAR,

    // Memory
    DEREF_8,      // Deref address from op stack to op stack
    DEREF_16,
    DEREF_32,
    DEREF_64,
    DEREF_STORE_8, // store something on address
    DEREF_STORE_16,
    DEREF_STORE_32,
    DEREF_STORE_64,
    PTR_FRAME,  // Push pointer to a local to op stack
    PTR_FRAME_CONST,
    PTR_PROG,   // Pointer to something indexed from program
    PTR_PROG_CONST,
    PTR_BC,

    // DEBUG
    ECHO_STACK, // Echo whole operand stack,
    ECHO_STACK_F,

    INCI_FRAME,       // Accepts local then adder
    INCI_PROG,
    DECI_FRAME,       // ... subtracter
    DECI_PROG,

    NATIVE_CALL,

    HALT,        // Halt the vm
    COUNT
};
}

