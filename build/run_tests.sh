#!/bin/bash
set -e
cd /workspace/problem_011
SRC=/workspace/problem_011/src
DATA=/workspace/problem_011/data
BUILD=/workspace/problem_011/build
mkdir -p "$BUILD"
GPP=${GPP:-g++-13}

fail=0
for grp in one two three four five six; do
  # skip .memcheck variants here (run separately with valgrind if available)
  cpp="$DATA/$grp/code.cpp"
  ans="$DATA/$grp/answer.txt"
  [ -f "$cpp" ] || continue
  out="$BUILD/$grp.out"
  bin="$BUILD/$grp.bin"
  echo "=== Building $grp ==="
  if ! $GPP -std=c++17 -O2 -Wall -Wextra -I"$SRC" "$cpp" -o "$bin" 2>"$BUILD/$grp.err"; then
    echo "COMPILE ERROR for $grp:"; cat "$BUILD/$grp.err"; fail=1; continue
  fi
  "$bin" > "$out" 2>&1 || true
  if [ -f "$ans" ]; then
    echo "=== Diff $grp (expected vs actual) ==="
    if diff <(cat "$ans") <(cat "$out") > "$BUILD/$grp.diff"; then
      echo "MATCH"
    else
      echo "DIFF FOUND:"
      cat "$BUILD/$grp.diff"
      fail=1
    fi
  else
    echo "=== Output $grp (no answer.txt to diff) ==="
    head -c 2000 "$out"; echo
  fi
done
echo "FAIL=$fail"
exit $fail
