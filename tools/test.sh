#!/usr/bin/env bash
set -euo pipefail

python3 tools/amalgamate.py --check

build_dir=${ISOCLINE_BUILD_DIR:-build/release}
generator_args=()
if command -v ninja >/dev/null 2>&1; then
    generator_args=(-G Ninja)
fi

cmake -S . -B "$build_dir" "${generator_args[@]}" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build_dir" --parallel 2
ctest --test-dir "$build_dir" -j 2 --output-on-failure --no-tests=error
printf 'hello\nexit\n' | "$build_dir/examples/isocline_example_basic" | grep -F hello
