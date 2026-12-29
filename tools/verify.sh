#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/verify
cxx="${CXX:-g++}"
flags=(-std=c++20 -Wall -Wextra -Wpedantic -Werror -pthread -Iinclude)
sources=(src/jobs.cpp src/scene.cpp)
"$cxx" "${flags[@]}" -O2 "${sources[@]}" tests/core_tests.cpp -o build/verify/ndr_tests
"$cxx" "${flags[@]}" -O2 "${sources[@]}" apps/headless.cpp -o build/verify/ndr_headless
"$cxx" "${flags[@]}" -O3 "${sources[@]}" benchmarks/benchmark.cpp -o build/verify/ndr_benchmark
build/verify/ndr_tests
build/verify/ndr_headless --agents 3000 --ticks 120 --workers 2
if [[ "${1:-}" == "--sanitizers" ]]; then
  "$cxx" "${flags[@]}" -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined "${sources[@]}" tests/core_tests.cpp -o build/verify/ndr_tests_san
  build/verify/ndr_tests_san
fi
