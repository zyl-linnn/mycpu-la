#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../.." && pwd)"
cd "${REPO_ROOT}"

cmake -S . -B build
cmake --build build
./build/mycpu_la --help
./build/mycpu_la --max-cycles=10 --stats
./build/mycpu_la --selftest

echo "[test] qemu wrapper smoke (template kv)"
./tests/scripts/qemu_trace_compare.sh \
	--trace ./tests/expected/quick_ref_qemu_style.kv \
	--mode pipeline \
	--max-cycles 32 \
	--skip-build

echo "[test] skip real qemu cpu-dump smoke on run_all.sh (linux wrapper parity pending)"
