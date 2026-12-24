#!/bin/sh

set -eu

PROGRAM="./elevator-simulation"
OUTPUT=$(mktemp)

trap 'rm -f "$OUTPUT"' EXIT

# Check invalid arguments
check_invalid() {
    if "$PROGRAM" "$@" > "$OUTPUT" 2>&1; then
        echo "FAIL: Invalid arguments accepted: $*"
        exit 1
    fi

    echo "PASS: Invalid arguments rejected: $*"
}

check_invalid
check_invalid 0
check_invalid -1
check_invalid abc
check_invalid 12abc
check_invalid 1001
check_invalid 2 3

# Run a simulation with three passengers
echo "Testing simulation with 3 passengers..."

"$PROGRAM" 3 > "$OUTPUT"

# Check successful completion
grep -q "=== Simulation completed ===" "$OUTPUT"

# Check that each passenger was transported exactly once
for id in 0 1 2; do
    count=$(grep -cF "Passenger P$id arrived" "$OUTPUT" || true)

    if [ "$count" -ne 1 ]; then
        echo "FAIL: Passenger $id was not transported exactly once"
        cat "$OUTPUT"
        exit 1
    fi
done

echo "PASS: Every passenger reached their destination"
echo "All tests passed!"