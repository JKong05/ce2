#!/usr/bin/env bash
#
# tools/run_eval.sh -- run the Task 4 evaluation matrix for the
# Queueing/Scheduling Lab and print a table of the results.
#
# Usage (from the repository root, after `make`):
#
#     ./tools/run_eval.sh
#
# What it runs, one run at a time (never concurrently):
#
#     fifo_sched, sjf_sched, stcf_sched, rr_sched
#         x workloads/expexp0.1.txt, expexp0.95.txt, expexp1.5.txt
#         at QUEUESIM_QUANTUM=0.01
#     rr_sched on workloads/expexp0.95.txt at QUEUESIM_QUANTUM=0.1 and 1.0
#
# Each run gets its own log directory
#     logs/eval/<scheduler>-<workload-basename>-q<quantum>/
# (via QUEUESIM_LOGDIR), which holds the simulator's three log files plus
# stdout.txt and stderr.txt for that run. The regular logs/*.out files are
# not touched. The raw RESULT lines of all runs are collected in
#     logs/eval/results.txt
# which is overwritten on every invocation.
#
# A run that fails (nonzero exit status, timeout, no RESULT line, or a
# scheduler that is not compiled into ./queuesim) is printed as a row
# "FAILED: <reason>" and the script carries on with the next run. The
# exit status is 1 if any run failed, 0 otherwise.
#
# Requirements: bash (4 or newer), a POSIX awk, and timeout(1) from
# coreutils (if timeout is missing the runs are made without a time limit).

set -u

# ---------------------------------------------------------------- settings

SCHEDULERS="fifo_sched sjf_sched stcf_sched rr_sched"
WORKLOADS="workloads/expexp0.1.txt workloads/expexp0.95.txt workloads/expexp1.5.txt"
DEFAULT_QUANTUM="0.01"
EXTRA_RR_WORKLOAD="workloads/expexp0.95.txt"
EXTRA_RR_QUANTA="0.1 1.0"
RUN_TIMEOUT=120
EVAL_DIR="logs/eval"
RESULTS_FILE="$EVAL_DIR/results.txt"

# ---------------------------------------------------------------- setup

# Work from the repository root (the directory above tools/), so the script
# also behaves when started from somewhere else.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)" || exit 1
cd "$ROOT" || exit 1

if [ ! -x ./queuesim ]; then
    echo "run_eval.sh: ./queuesim not found or not executable in $ROOT" >&2
    echo "run_eval.sh: run 'make' first" >&2
    exit 1
fi

TIMEOUT_CMD=""
if command -v timeout >/dev/null 2>&1; then
    TIMEOUT_CMD="timeout $RUN_TIMEOUT"
else
    echo "run_eval.sh: warning: timeout(1) not found, runs are not time-limited" >&2
fi

# The names of the schedulers compiled into the binary. Running queuesim
# with no arguments prints its usage, the list of registered schedulers
# (one per line, indented) and the environment variables, then exits
# nonzero; that nonzero status is expected here.
REGISTERED="$(./queuesim 2>&1 | awk '/^available schedulers:/{on=1; next} /^environment:/{on=0} on && NF==1 {print $1}')"

is_registered() {  # scheduler-name
    local s
    for s in $REGISTERED; do
        [ "$s" = "$1" ] && return 0
    done
    return 1
}

# value of one key=value field of a RESULT line (empty if absent)
field() {  # result-line key
    local tok
    for tok in $1; do
        case "$tok" in
            "$2="*) printf '%s\n' "${tok#*=}"; return 0 ;;
        esac
    done
    return 1
}

mkdir -p "$EVAL_DIR" || exit 1
: > "$RESULTS_FILE" || exit 1

FAILED=0
TOTAL=0

printf '%-12s %-24s %-8s %-11s %-15s %-13s %-12s %-7s %-10s\n' \
    scheduler workload quantum compl/arr mean_turnaround mean_response mean_waiting timers dispatches
printf '%-12s %-24s %-8s %-11s %-15s %-13s %-12s %-7s %-10s\n' \
    ------------ ------------------------ -------- ----------- --------------- ------------- ------------ ------- ----------

# ---------------------------------------------------------------- one run

run_one() {  # scheduler workload quantum
    local sched="$1" wl="$2" q="$3"
    local base logdir out err rc line nlines reason
    local completed arrived unrec qlen ta resp wait timers disp note

    TOTAL=$((TOTAL + 1))

    base="$(basename "$wl" .txt)"
    logdir="$EVAL_DIR/$sched-$base-q$q"

    reason=""
    if ! is_registered "$sched"; then
        reason="scheduler $sched is not compiled into ./queuesim (check SCHED_SOURCES in the Makefile)"
    elif [ ! -f "$wl" ]; then
        reason="workload $wl not found"
    fi

    if [ -z "$reason" ]; then
        rm -rf "$logdir"
        mkdir -p "$logdir"
        out="$logdir/stdout.txt"
        err="$logdir/stderr.txt"

        # shellcheck disable=SC2086  # TIMEOUT_CMD is intentionally unquoted
        ( QUEUESIM_QUANTUM="$q" QUEUESIM_LOGDIR="$logdir" \
            $TIMEOUT_CMD ./queuesim "$sched" "$wl" > "$out" 2> "$err" ) 2>/dev/null
        rc=$?

        if [ "$rc" -eq 124 ]; then
            reason="timed out after ${RUN_TIMEOUT}s"
        elif [ "$rc" -ne 0 ]; then
            reason="exit status $rc (see $err)"
        else
            nlines="$(grep -c '^RESULT ' "$out")"
            if [ "$nlines" -ne 1 ]; then
                reason="expected exactly one RESULT line, found $nlines (see $out)"
            fi
        fi
    fi

    if [ -n "$reason" ]; then
        FAILED=$((FAILED + 1))
        printf '%-12s %-24s %-8s FAILED: %s\n' "$sched" "$wl" "$q" "$reason"
        printf '# FAILED scheduler=%s workload=%s quantum=%s reason=%s\n' "$sched" "$wl" "$q" "$reason" >> "$RESULTS_FILE"
        return 1
    fi

    line="$(grep '^RESULT ' "$out")"
    printf '%s\n' "$line" >> "$RESULTS_FILE"

    completed="$(field "$line" completed)"
    arrived="$(field "$line" arrived)"
    unrec="$(field "$line" unrecorded_service)"
    qlen="$(field "$line" queue_len)"
    ta="$(field "$line" mean_turnaround)"
    resp="$(field "$line" mean_response)"
    wait="$(field "$line" mean_waiting)"
    timers="$(field "$line" timer_interrupts)"
    disp="$(field "$line" dispatches)"

    # things that are not failures of the run but mean the scheduler is wrong
    note=""
    [ "$completed" = "$arrived" ] || note="$note WARNING:completed!=arrived"
    [ "${unrec:-0}" = "0" ] || note="$note WARNING:unrecorded_service=$unrec"
    [ "${qlen:-0}" = "0" ] || note="$note WARNING:queue_len=$qlen"

    printf '%-12s %-24s %-8s %-11s %-15s %-13s %-12s %-7s %-10s%s\n' \
        "$sched" "$wl" "$q" "$completed/$arrived" "$ta" "$resp" "$wait" "$timers" "$disp" "$note"
    return 0
}

# ---------------------------------------------------------------- the matrix

for sched in $SCHEDULERS; do
    for wl in $WORKLOADS; do
        run_one "$sched" "$wl" "$DEFAULT_QUANTUM"
    done
done
for q in $EXTRA_RR_QUANTA; do
    run_one rr_sched "$EXTRA_RR_WORKLOAD" "$q"
done

# ---------------------------------------------------------------- summary

echo
echo "runs: $TOTAL, failed: $FAILED"
echo "RESULT lines: $RESULTS_FILE"
echo "per-run logs:  $EVAL_DIR/<scheduler>-<workload>-q<quantum>/"

if [ "$FAILED" -ne 0 ]; then
    exit 1
fi
exit 0
