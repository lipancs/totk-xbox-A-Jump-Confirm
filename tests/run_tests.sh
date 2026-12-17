#!/bin/sh
set -eu

cd "$(dirname "$0")/.."
mkdir -p build/tests
g++ -std=c++17 -Wall -Wextra -Werror -Isrc \
    tests/test_core.cpp \
    src/xac/main_module.cpp \
    src/xac/ability_state.cpp \
    src/xac/input_state.cpp \
    src/xac/key_map.cpp \
    src/xac/option_setting.cpp \
    src/xac/ui_context.cpp \
    -o build/tests/test_core
./build/tests/test_core
