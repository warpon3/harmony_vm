cmake_minimum_required(VERSION 4.4)
project(harmony_vm)

set(CMAKE_CXX_STANDARD 23)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(${CMAKE_SOURCE_DIR}/src/include)

add_executable(harmony_vm src/vm/main.cpp src/vm/LocalStore.cpp src/vm/VM.cpp src/vm/VMStack.cpp
        )

add_executable(harmony_assembler src/assembler/main.cpp)