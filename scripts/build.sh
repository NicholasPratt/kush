#!/bin/sh
# Builds Kush and its tests into build/. Uses Homebrew's LLVM on a Mac that has it, since Tracktion
# Engine needs a newer compiler than Xcode 15's.
set -eu
cd "$(dirname "$0")/.."
if [ ! -f build/CMakeCache.txt ]; then
    set --
    for llvm in /opt/homebrew/opt/llvm /usr/local/opt/llvm; do
        if [ -x "$llvm/bin/clang++" ]; then
            set -- "-DCMAKE_C_COMPILER=$llvm/bin/clang" "-DCMAKE_CXX_COMPILER=$llvm/bin/clang++"
            break
        fi
    done
    command -v ninja >/dev/null && set -- -G Ninja "$@"
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release "$@"
fi
cmake --build build --parallel --target Kush KushTests
