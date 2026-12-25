#!/bin/bash
set -eu
cd "$(dirname "$0")"
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase)" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/parser_test
open build/Spectra.app
