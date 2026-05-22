#!/usr/bin/env bash
set -euo pipefail

echo "[demo] configure"
cmake -S . -B build

echo "[demo] build"
cmake --build build

EXE=./build/mycpu_la
if [[ ! -x "$EXE" ]]; then
  EXE=./build/Debug/mycpu_la.exe
fi

echo "[demo] full built-in demo"
"$EXE" --demo

echo "[demo] built-in selftest"
"$EXE" --selftest

echo "[demo] difftest roundtrip"
"$EXE" --max-cycles=32 --difftest-dump=./tests/expected/quick_ref.csv
"$EXE" --max-cycles=32 --difftest-compare=./tests/expected/quick_ref.csv

echo "[demo] done"
