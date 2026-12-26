#!/usr/bin/env bash
set -euo pipefail
python3 tools/amalgamate.py --check
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build -j 2 --output-on-failure --no-tests=error
printf 'hello\nexit\n' | build/test/isocline_example | grep -F hello
