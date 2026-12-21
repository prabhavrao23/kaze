#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p .build
for test in gearing drive racing handling calibration precision field; do
    clang++ -std=c++20 -O3 "tests/$test.cpp" -o ".build/$test"
    ".build/$test" > ".build/$test.log" || { tail -15 ".build/$test.log"; exit 1; }
    tail -2 ".build/$test.log"
done
if [[ "${1:-}" == "--full" ]]; then
    clang++ -std=c++20 -O3 -ffast-math tests/field.cpp -o .build/field-full
    .build/field-full --full > .build/field-full.log
    tail -2 .build/field-full.log
fi
./Kaze.app/Contents/MacOS/Kaze --inputs
codesign --verify --strict --verbose Kaze.app
