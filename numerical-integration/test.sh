#!/usr/bin/env bash
# Build outside the source tree and clean up on exit.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
flags=(-std=c++17 -Wall -Wextra -Wpedantic)
"${CXX:-g++}" "${flags[@]}" numerical-integration/tests.cpp -o "$work/tests"
"${CXX:-g++}" "${flags[@]}" mycppfile.cpp -o "$work/practice"
"$work/tests"

count=0
expect() {
    local status=$1 pattern=$2 actual=0 output
    shift 2
    output=$("$work/practice" "$@" 2>&1) || actual=$?
    if [[ $actual != "$status" || $output != *"$pattern"* ]]; then
        printf 'FAIL  %s (exit %s)\n%s\n' "$*" "$actual" "$output" >&2
        exit 1
    fi
    ((count+=1))
}

expect 0 '2.7037037037' all square 0 2 6
expect 0 ' = 2.66666666667' s13 square 0 2 2
expect 0 ' = 2.66666666667' s38 square 0 2 3
expect 0 ' = 4' s38 cube 0 2 6
expect 0 'Reference = 2 ' s13 sin 0 3.141592653589793 12
expect 0 '1.15015177436' trap root 0 1 5
expect 0 '471.333333333' s13 table 0 2 0 16 29 40 39 35 37 27 25
expect 0 'Skipped.' all square 0 2 5
expect 0 'middle rows included' trap square 0 2 32
expect 1 'even n' s13 square 0 2 3
expect 1 'divisible by 3' s38 square 0 2 4
expect 1 'Invalid number' trap square 0 2 2.5
expect 1 'Invalid number' trap square 0x 2 6
expect 1 'Invalid number' trap square 0 inf 6
expect 1 'readings' all table 0 2 1
expect 1 'Missing inputs' trap
expect 1 'Choose trap' bad square 0 1 4
expect 1 'Choose square' trap unknown 0 1 4
expect 0 '2.7037037037' <<< $'s13 square 0 2 3\n\nq'
echo "$count CLI checks passed"
