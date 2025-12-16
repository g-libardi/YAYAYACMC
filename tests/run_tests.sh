#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="${ROOT_DIR}/yayayacmc"
LEXBIN="${ROOT_DIR}/lexdump"
INPUT_DIR="${ROOT_DIR}/tests/inputs"
EXP_DIR="${ROOT_DIR}/tests/expected"

cd "$ROOT_DIR"
make -s clean
make -s

fail=0

normalize_newlines() {
  local src="$1"
  local dst="$2"
  python3 - "$src" "$dst" <<'PY'
import sys
from pathlib import Path

src = Path(sys.argv[1])
dst = Path(sys.argv[2])
data = src.read_bytes()
dst.write_bytes(data.rstrip(b"\n"))
PY
}

for in_file in "${INPUT_DIR}"/*.cminus; do
  base="$(basename "$in_file" .cminus)"
  exp_out="${EXP_DIR}/${base}.out"
  exp_err="${EXP_DIR}/${base}.err"
  exp_code="${EXP_DIR}/${base}.code"

  out_tmp="$(mktemp)"
  err_tmp="$(mktemp)"
  out_norm="$(mktemp)"
  err_norm="$(mktemp)"
  exp_out_norm="$(mktemp)"
  exp_err_norm="$(mktemp)"

  runner="$BIN"
  if [[ "$base" == t* ]]; then
    runner="$LEXBIN"
  fi

  set +e
  "$runner" "$in_file" >"$out_tmp" 2>"$err_tmp"
  code=$?
  set -e

  if [[ ! -f "$exp_code" ]]; then
    echo "[FAIL] ${base}: missing expected exit code file: ${exp_code}"
    fail=1
  else
    exp_c="$(tr -d '\r\n\t ' < "$exp_code")"
    if [[ "$code" != "$exp_c" ]]; then
      echo "[FAIL] ${base}: exit code: got ${code}, expected ${exp_c}"
      fail=1
    fi
  fi

  if [[ ! -f "$exp_out" ]]; then
    echo "[FAIL] ${base}: missing expected stdout file: ${exp_out}"
    fail=1
  else
    normalize_newlines "$exp_out" "$exp_out_norm"
    normalize_newlines "$out_tmp" "$out_norm"
  fi

  if [[ -f "$exp_out" ]] && ! diff -u "$exp_out_norm" "$out_norm" >/dev/null; then
    echo "[FAIL] ${base}: stdout mismatch"
    diff -u "$exp_out_norm" "$out_norm" || true
    fail=1
  fi

  if [[ -f "$exp_err" ]]; then
    normalize_newlines "$exp_err" "$exp_err_norm"
    normalize_newlines "$err_tmp" "$err_norm"
    if ! diff -u "$exp_err_norm" "$err_norm" >/dev/null; then
      echo "[FAIL] ${base}: stderr mismatch"
      diff -u "$exp_err_norm" "$err_norm" || true
      fail=1
    fi
  else
    if [[ -s "$err_tmp" ]]; then
      echo "[FAIL] ${base}: unexpected stderr output"
      cat "$err_tmp"
      fail=1
    fi
  fi

  rm -f "$out_tmp" "$err_tmp" "$out_norm" "$err_norm" "$exp_out_norm" "$exp_err_norm"
done

if [[ "$fail" -ne 0 ]]; then
  exit 1
fi

echo "[OK] All lexer tests passed."


