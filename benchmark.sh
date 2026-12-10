#!/bin/bash
# benchmark.sh - compile and run the benchmark, then draw the graphs.
# Real measurements are written to results/results.csv.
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
echo "Compiling benchmark with $COMPILER (optimised, -O2) ..."
if ! $COMPILER -std=c++17 -O2 -Wall -Wextra -o build/benchmark benchmark/benchmark.cpp src/editor.cpp; then
  echo "ERROR: the benchmark did not compile."
  exit 1
fi

echo "Running benchmark (takes a few seconds) ..."
if ! ./build/benchmark; then
  echo "ERROR: the benchmark reported a problem (see above)."
  exit 1
fi

# Graphs need Python 3 and matplotlib
if ! command -v python3 >/dev/null 2>&1; then
  echo "ERROR: python3 not found. Install it from https://www.python.org/downloads/ or with: brew install python"
  exit 1
fi
if ! python3 -c "import matplotlib" >/dev/null 2>&1; then
  echo "matplotlib is missing. Install it with:   pip3 install matplotlib"
  echo "Then run ./benchmark.sh again. (results/results.csv was already saved.)"
  exit 1
fi
python3 benchmark/generate_graphs.py || exit 1
echo "Done. Results: results/results.csv  and the three PNG graphs in results/."
