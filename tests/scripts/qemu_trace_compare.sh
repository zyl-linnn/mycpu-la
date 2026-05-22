#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/../.." && pwd)"
cd "$REPO_ROOT"

usage() {
  cat <<'EOF'
Usage:
  bash tests/scripts/qemu_trace_compare.sh --trace <trace_path> [--mode single|pipeline] [--max-cycles N]
  bash tests/scripts/qemu_trace_compare.sh --qemu-trace <trace_path> [--mode single|pipeline] [--max-cycles N]
  bash tests/scripts/qemu_trace_compare.sh --qemu-exe <qemu_executable> [--qemu-arg <arg>]... [--qemu-trace <trace_path>] [--mode single|pipeline] [--max-cycles N]
  bash tests/scripts/qemu_trace_compare.sh --qemu-cmd "<qemu command>" [--qemu-trace <trace_path>] [--mode single|pipeline] [--max-cycles N]

Legacy positional form is still supported:
  bash tests/scripts/qemu_trace_compare.sh <trace_path> [single|pipeline] [max_cycles]
EOF
}

TRACE_PATH=""
MODE="pipeline"
MAX_CYCLES="100000"
QEMU_COMMAND=""
QEMU_EXE=""
QEMU_ARGS=()
QEMU_TRACE_PATH=""
RAW_TRACE_PATH="tests/tmp/qemu_raw.log"
PREPARED_TRACE_PATH="tests/tmp/qemu_prepared.kv"

while [[ $# -gt 0 ]]; do
  case "$1" in
    --trace)
      TRACE_PATH="$2"
      shift 2
      ;;
    --mode)
      MODE="$2"
      shift 2
      ;;
    --max-cycles)
      MAX_CYCLES="$2"
      shift 2
      ;;
    --qemu-cmd)
      QEMU_COMMAND="$2"
      shift 2
      ;;
    --qemu-exe)
      QEMU_EXE="$2"
      shift 2
      ;;
    --qemu-arg)
      QEMU_ARGS+=("$2")
      shift 2
      ;;
    --qemu-trace)
      QEMU_TRACE_PATH="$2"
      shift 2
      ;;
    --raw-trace)
      RAW_TRACE_PATH="$2"
      shift 2
      ;;
    --prepared-trace)
      PREPARED_TRACE_PATH="$2"
      shift 2
      ;;
    --skip-build)
      SKIP_BUILD=1
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    --)
      shift
      break
      ;;
    -*)
      echo "unknown option: $1"
      usage
      exit 1
      ;;
    *)
      if [[ -z "$TRACE_PATH" ]]; then
        TRACE_PATH="$1"
      elif [[ "$1" == "single" || "$1" == "pipeline" ]]; then
        MODE="$1"
      elif [[ "$1" =~ ^[0-9]+$ ]]; then
        MAX_CYCLES="$1"
      else
        echo "unknown positional argument: $1"
        usage
        exit 1
      fi
      shift
      ;;
  esac
done

if [[ -z "$TRACE_PATH" && -z "$QEMU_COMMAND" && -z "$QEMU_EXE" && -z "$QEMU_TRACE_PATH" ]]; then
  echo "please provide at least one input: --trace, --qemu-cmd, --qemu-exe, or --qemu-trace"
  usage
  exit 1
fi

first_state_line() {
  awk '
    {
      line = $0
      sub(/^[ \t\r\n]+/, "", line)
      sub(/[ \t\r\n]+$/, "", line)
      if (line != "" && line !~ /^#/) {
        print line
        exit
      }
    }
  ' "$1"
}

trace_kind() {
  local line
  line="$(first_state_line "$1")"
  if [[ -z "$line" ]]; then
    echo "trace file is empty: $1"
    return 1
  fi
  if [[ "$line" == *","* && "$line" != *"="* ]]; then
    echo csv
  else
    echo text
  fi
}

prepare_key_value_trace() {
  local source="$1"
  local dest="$2"
  mkdir -p "$(dirname "$dest")"

  awk '
    {
      line = $0
      sub(/^[ \t\r\n]+/, "", line)
      sub(/[ \t\r\n]+$/, "", line)
      if (line == "" || line ~ /^#/) {
        next
      }

      lower = tolower(line)
      if (lower ~ /pc=/ && lower ~ /(r0|x0)=/ && lower ~ /(r31|x31)=/) {
        print line
      }
    }
  ' "$source" > "$dest"

  local count
  count="$(wc -l < "$dest" | tr -d '[:space:]')"
  if [[ "$count" == "0" ]]; then
    rm -f "$dest"
    echo "no usable key=value state lines found in: $source"
    return 1
  fi

  echo "$count"
}

if [[ "${SKIP_BUILD:-0}" != "1" ]]; then
  echo "[qemu-compare] configure"
  cmake -S . -B build

  echo "[qemu-compare] build"
  cmake --build build
fi

EXE="./build/mycpu_la"
if [[ ! -x "$EXE" ]]; then
  EXE="./build/Debug/mycpu_la.exe"
fi
if [[ ! -x "$EXE" ]]; then
  echo "mycpu_la executable not found under build output paths"
  exit 1
fi

mkdir -p tests/tmp

if [[ -n "$QEMU_EXE" ]]; then
  echo "[qemu-compare] run qemu executable"
  mkdir -p "$(dirname "$RAW_TRACE_PATH")"
  "$QEMU_EXE" "${QEMU_ARGS[@]}" 2>&1 | tee "$RAW_TRACE_PATH"
elif [[ -n "$QEMU_COMMAND" ]]; then
  echo "[qemu-compare] run qemu command"
  mkdir -p "$(dirname "$RAW_TRACE_PATH")"
  eval "$QEMU_COMMAND" 2>&1 | tee "$RAW_TRACE_PATH"
fi

SOURCE_TRACE_PATH=""
if [[ -n "$QEMU_TRACE_PATH" ]]; then
  if [[ ! -f "$QEMU_TRACE_PATH" ]]; then
    if { [[ -n "$QEMU_EXE" ]] || [[ -n "$QEMU_COMMAND" ]]; } && [[ -f "$RAW_TRACE_PATH" ]]; then
      echo "[qemu-compare] QEMU trace file not found after command, falling back to raw stdout trace"
      SOURCE_TRACE_PATH="$RAW_TRACE_PATH"
    else
      echo "QEMU trace file not found: $QEMU_TRACE_PATH"
      exit 1
    fi
  else
    SOURCE_TRACE_PATH="$QEMU_TRACE_PATH"
  fi
elif [[ -n "$QEMU_EXE" ]]; then
  if [[ ! -f "$RAW_TRACE_PATH" ]]; then
    echo "QEMU raw trace not found after executable run: $RAW_TRACE_PATH"
    exit 1
  fi
  SOURCE_TRACE_PATH="$RAW_TRACE_PATH"
elif [[ -n "$QEMU_COMMAND" ]]; then
  if [[ ! -f "$RAW_TRACE_PATH" ]]; then
    echo "QEMU raw trace not found after command: $RAW_TRACE_PATH"
    exit 1
  fi
  SOURCE_TRACE_PATH="$RAW_TRACE_PATH"
else
  if [[ ! -f "$TRACE_PATH" ]]; then
    echo "trace file not found: $TRACE_PATH"
    exit 1
  fi
  SOURCE_TRACE_PATH="$TRACE_PATH"
fi

echo "[qemu-compare] source trace: $SOURCE_TRACE_PATH"

KIND="$(trace_kind "$SOURCE_TRACE_PATH")"
TRACE_TO_COMPARE="$SOURCE_TRACE_PATH"
if [[ "$KIND" != "csv" ]]; then
  TRACE_TO_COMPARE="${PREPARED_TRACE_PATH}"
  COUNT="$(prepare_key_value_trace "$SOURCE_TRACE_PATH" "$TRACE_TO_COMPARE")"
  echo "[qemu-compare] prepared key=value trace: $TRACE_TO_COMPARE ($COUNT steps)"
  FIRST_STEP="$(first_state_line "$TRACE_TO_COMPARE")"
  if [[ -n "$FIRST_STEP" ]]; then
    echo "[qemu-compare] first step: $FIRST_STEP"
  fi
else
  echo "[qemu-compare] using csv trace: $TRACE_TO_COMPARE"
fi

echo "[qemu-compare] run compare"
"$EXE" --mode="$MODE" --max-cycles="$MAX_CYCLES" --difftest-compare="$TRACE_TO_COMPARE"

echo "[qemu-compare] pass"
