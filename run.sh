#!/bin/bash
# run.sh - compile and start the web version of the project.
# Usage (from anywhere):   ./run.sh          (port 8080)
#                          ./run.sh 8090     (another port)

# Go to the folder that contains this script (the project root)
cd "$(dirname "$0")" || { echo "ERROR: cannot enter the project folder."; exit 1; }

PORT="${1:-8080}"

# 1. Check that we really are in the project root
for f in src/editor.cpp src/editor.h src/stack.h backend/server.cpp frontend/index.html; do
  if [ ! -f "$f" ]; then
    echo "ERROR: missing file '$f'."
    echo "Make sure you unzipped the whole project and run ./run.sh from inside DSA_Undo_Redo_Editor."
    exit 1
  fi
done

# 2. Check the C++ compiler
if command -v g++ >/dev/null 2>&1; then
  COMPILER=g++
elif command -v clang++ >/dev/null 2>&1; then
  COMPILER=clang++
else
  echo "ERROR: no C++ compiler found."
  echo "On a Mac, install Apple's command line tools by typing:"
  echo "    xcode-select --install"
  echo "Then run ./run.sh again."
  exit 1
fi

# 3. Compile
mkdir -p build
echo "Compiling with $COMPILER ..."
if ! $COMPILER -std=c++17 -Wall -Wextra -O2 -o build/server backend/server.cpp src/editor.cpp; then
  echo "ERROR: compilation failed. Read the first error message above."
  exit 1
fi
echo "Compiled OK."

# 4. Start the server (stop it with Ctrl+C)
echo ""
echo "Starting server. Open this address in Chrome or Safari:"
echo "    http://127.0.0.1:$PORT/"
echo ""
exec ./build/server "$PORT"
