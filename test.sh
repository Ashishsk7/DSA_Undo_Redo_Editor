#!/bin/bash
# test.sh - compile and run all automated tests.
# Exit status is 0 when every test passes and 1 when any test fails.
cd "$(dirname "$0")" || { echo "ERROR: cannot enter the project folder."; exit 1; }

if command -v g++ >/dev/null 2>&1; then
  COMPILER=g++
elif command -v clang++ >/dev/null 2>&1; then
  COMPILER=clang++
else
  echo "ERROR: no C++ compiler found. On a Mac run:  xcode-select --install"
  exit 1
fi

mkdir -p build results
echo "Compiling tests with $COMPILER ..."
if ! $COMPILER -std=c++17 -Wall -Wextra -o build/tests tests/tests.cpp src/editor.cpp; then
  echo "ERROR: the tests did not compile."
  exit 1
fi

# Run the tests, show the output and also save it in results/test_output.txt
./build/tests | tee results/test_output.txt
STATUS=${PIPESTATUS[0]}

if [ "$STATUS" -eq 0 ]; then
  echo "test.sh: PASS (all tests passed)"
else
  echo "test.sh: FAIL (see the [FAIL] lines above)"
fi
exit "$STATUS"
