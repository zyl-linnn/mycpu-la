# Test Plan (Stage 1)

> 说明：这是仓库内部的早期测试计划备忘，保留给维护和回溯使用；正式结项提交请以 `结项交付包_20260423/` 下的资料为准。

## Smoke tests

- Launch without arguments
- Launch with `--help`
- Launch with `--max-cycles 20 --stats`

## Loader tests

- Load a valid ELF64 file
- Reject invalid ELF magic
- Reject unsupported class/endian

## Regression gate

- Build succeeds on CMake
- `run_all.ps1` returns non-zero on failures
- `run_all.ps1` includes QEMU wrapper smoke against template key/value trace
- If `tests/tmp/qemu_zero.log` and `tests/tmp/sample_qemu_guest_zero.elf` exist, `run_all.ps1` also runs real QEMU CPU-dump smoke
- `delivery_gate.ps1` runs `run_all.ps1` + `demo_full.ps1` and produces `tests/tmp/delivery_gate_summary.txt`
