#!/usr/bin/env bash
#
# runtests.sh -- run the handout's tests against one implementation,
# one at a time, with debugging off and a time limit.
#
# Usage:  ./runtests.sh spinlock|mutex|semaphore [repeat]
#
# Each line says PASS, FAIL (one of the harness's checks failed), HANG (the
# time limit expired: deadlock or livelock), or CRASH, plus the harness's
# own Duration for the run. Use it often, and when something fails, rerun
# that one command by hand.

impl="${1:-}"; repeat="${2:-1}"
case "$impl" in spinlock|mutex|semaphore) ;; *) echo "usage: $0 spinlock|mutex|semaphore [repeat]"; exit 2;; esac
dir="$(cd "$(dirname "$0")" && pwd)/${impl}_implementation"
LIMIT="${LIMIT:-60}"   # seconds per test; grading uses 60

# name|nump numc size numo  (the blocking implementations get a smaller single-slot test)
TESTS=(
  "one-to-one-single-slot|1 1 1 1000000"
  "one-to-one-big-ring|1 1 1024 1000000"
  "two-by-two|2 2 1024 1000000"
  "crowded-single-slot|4 4 1 100000"
  "one-to-many|1 8 16 200000"
  "many-to-one|8 1 16 200000"
  "many-to-many|16 16 16 200000"
  "odd-numbers|3 5 7 100003"
)

cd "$dir" || exit 2
echo "== building $impl with DEBUG_OUTPUT=0 =="
make clean >/dev/null 2>&1
make CC="gcc -Wall -g -pthread -DDEBUG_OUTPUT=0" || exit 1

fails=0
for ((r = 1; r <= repeat; r++)); do
  for t in "${TESTS[@]}"; do
    name="${t%%|*}"; args="${t#*|}"
    if [ "$impl" != "spinlock" ] && [ "$name" = "one-to-one-single-slot" ]; then args="1 1 1 100000"; fi
    out=$(timeout "$LIMIT" ./harness $args 2>/dev/null); rc=$?
    secs=$(echo "$out" | awk '/^Duration:/ {printf "%.2f", $2}')
    [ -n "$secs" ] || secs="-"
    if   [ $rc -eq 124 ]; then verdict="HANG (>${LIMIT}s)"
    elif echo "$out" | grep -q '^FAIL:'; then verdict="FAIL  $(echo "$out" | grep -m1 '^FAIL:')"
    elif [ $rc -ne 0 ]; then verdict="CRASH (exit $rc)"
    elif [ "$(echo "$out" | grep -c '^PASS:')" -eq 3 ]; then verdict="PASS"
    else verdict="FAIL  (incomplete output)"; fi
    [ "$verdict" = "PASS" ] || fails=$((fails + 1))
    printf "  %-24s %-18s %8ss  %s\n" "$name" "$(echo "$args" | tr ' ' ',')" "$secs" "$verdict"
  done
done
echo "== $impl: $fails failure(s) over $repeat run(s) of ${#TESTS[@]} tests =="
exit $(( fails > 0 ))
