#!/usr/bin/env bash

set -u

project_dir="$(cd "$(dirname "$0")/.." && pwd)"
output_dir="$project_dir/tests/output"
dispatcher="$project_dir/dispatcher"
mkdir -p "$output_dir"

run_valid() {
    local name="$1"
    local ranks="$2"
    local status
    mpirun --allow-run-as-root -np "$ranks" "$dispatcher" "$project_dir/tests/input/$name.txt" > "$output_dir/$name.out" 2>&1
    status=$?
    if [ "$status" -eq 0 ]; then
        printf 'PASS %s\n' "$name"
        return 0
    fi
    printf 'FAIL %s (exit %s)\n' "$name" "$status"
    return 1
}

run_invalid() {
    local status
    mpirun --allow-run-as-root -np 2 "$dispatcher" "$project_dir/tests/input/jobs_invalid.txt" > "$output_dir/jobs_invalid.out" 2>&1
    status=$?
    if [ "$status" -ne 0 ] && grep -q 'Invalid input at line' "$output_dir/jobs_invalid.out"; then
        printf 'PASS jobs_invalid (rejected invalid input)\n'
        return 0
    fi
    printf 'FAIL jobs_invalid (exit %s)\n' "$status"
    return 1
}

failures=0
run_valid jobs_small 2 || failures=$((failures + 1))
run_valid jobs_mixed 4 || failures=$((failures + 1))
run_valid jobs_large 4 || failures=$((failures + 1))
run_valid jobs_wait 3 || failures=$((failures + 1))
run_invalid || failures=$((failures + 1))

if [ "$failures" -ne 0 ]; then
    exit 1
fi
