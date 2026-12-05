#!/bin/bash
set -euo pipefail

FLAGS="-std=c++23 -Wextra -Wall -Wpedantic -Isrc/include -O2 -flto=auto -DNDEBUG -ffunction-sections -fdata-sections -Wl,--gc-sections -s -fno-plt -fno-semantic-interposition -fno-asynchronous-unwind-tables -fno-exceptions -fno-rtti"

mkdir -p release
g++ $FLAGS src/vm/*.cpp -o release/harmony_vm