#!/usr/bin/env bash
# Runs sarl2py on every tests/integration/inputs/*.sarl and compares the
# output with tests/integration/expected/<same name>.py

BIN=./build/sarl2py
failed=0

for input in tests/integration/inputs/*.sarl; do
    name=$(basename "$input" .sarl)
    expected=tests/integration/expected/$name.py
    actual=/tmp/$name.py

    "$BIN" "$input" > "$actual"

    if diff -q "$actual" "$expected" > /dev/null; then
        echo "PASS $name"
    else
        echo "FAIL $name"
        failed=1
    fi
done

exit $failed
