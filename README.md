# Undo History for a Text Editor (Stacks)

**DSA-II Case Study 3** | Ashish Gupta | Roll No. 150096725084 | Cohort: Jeff Beos
BTech CSE, Second Year, Semester 3 | School of Future Tech, ITM Skills University

Undo/redo for a text editor using two stacks, implemented in C++ in **two ways** and compared:
**A. snapshot-based** (save a full copy of the document) and **B. inverse-operation-based** (save only the operation that reverses the edit).
A local web page talks to the real C++ code through a small C++ web server. Everything works offline.

## Folder structure
```
src/        main.cpp (console menu), stack.h (our Stack), editor.h, editor.cpp (both algorithms)
backend/    server.cpp (local web server that calls the C++ editor)
frontend/   index.html, style.css, script.js (display only; no undo/redo logic)
tests/      tests.cpp (automated tests)
benchmark/  benchmark.cpp, generate_graphs.py
results/    results.csv, test_results.csv, test_output.txt, runtime_comparison.png,
            memory_comparison.png, two_stack_diagram.png
docs/       Algorithm_Design.md, Test_Cases.md, Beginner_Explanation.md,
            Final_Report.pdf, Presentation.pptx
assets/     university_logo.png
run.sh  test.sh  benchmark.sh
```

## 1. Prerequisites (macOS)
1. **A C++ compiler.** Open Terminal and type `g++ --version`. If a window asks to install developer tools, accept it. If you get "command not found", install Apple's command line tools:
   ```
   xcode-select --install
   ```
2. **Python 3 with matplotlib** (only needed for drawing graphs in step 7):
   ```
   python3 --version
   pip3 install matplotlib
   ```
   If `python3` is missing: `brew install python` (needs Homebrew, see https://brew.sh) or download it from https://www.python.org/downloads/.
3. A web browser (Chrome or Safari).

No internet is needed after these are installed.

## 2. Open the project
1. Unzip `DSA_Undo_Redo_Editor_Ashish_Gupta.zip`. You get a folder `DSA_Undo_Redo_Editor`.
2. In VS Code: **File > Open Folder...** and choose `DSA_Undo_Redo_Editor`.
3. Open the terminal inside VS Code: **Terminal > New Terminal**. It starts in the project folder (the "project root"). All commands below are typed there.
4. First time only, make the scripts runnable (some unzip tools drop this permission):
   ```
   chmod +x run.sh test.sh benchmark.sh
   ```

## 3. Compile the project
`./run.sh` compiles the web server for you. To compile the other programs by hand (from the project root):
```
mkdir -p build
g++ -std=c++17 -Wall -Wextra -o build/console src/main.cpp src/editor.cpp      # console program
g++ -std=c++17 -Wall -Wextra -O2 -o build/server backend/server.cpp src/editor.cpp   # web server
```
Run the console version with `./build/console` (type the menu number and press Return).

## 4. Start the backend (web version)
```
./run.sh
```
It checks the files, checks the compiler, compiles, and prints the address. To use another port: `./run.sh 8090`.

## 5. Open the webpage
Open **http://127.0.0.1:8080/** in your browser (use the port you chose). Do **not** double-click `index.html`: the page needs the backend.

Using the page: choose the approach at the top of the editor; select Insert, Delete or Replace, fill in position (and length/text) and press the action button; use Undo, Redo and Clear document. Clicking or selecting text in the document fills the position and length boxes. The right side shows the real undo and redo stacks returned by C++ (TOP marks the next item to be removed). **Switching approach keeps the text but clears undo and redo history.** The comparison dashboard is at the bottom.

## 6. Run the tests
```
./test.sh
```
It compiles `tests/tests.cpp`, runs every test on both approaches, prints PASS/FAIL with expected and actual values, saves `results/test_output.txt` and `results/test_results.csv`, and returns a failure status if any test fails.

## 7. Run the benchmarks
```
./benchmark.sh
```
Compiles with `-O2`, runs the measurements (a few seconds), saves `results/results.csv` and redraws the three PNG graphs. Times change a little on every computer and run; the trends should stay the same. If you re-run it, the numbers in the report and slides (which came from the run shipped in this ZIP) will differ slightly from your new CSV.

## 8. Stop the server
Click in the Terminal window where it is running and press **Ctrl+C**.

## 9. Common errors and solutions
| Message / problem | Solution |
|-------------------|----------|
| `permission denied: ./run.sh` | `chmod +x run.sh test.sh benchmark.sh` or run `bash run.sh` |
| `no C++ compiler found` | `xcode-select --install`, then try again |
| `port 8080 is already in use` | Stop the other server with Ctrl+C, or use `./run.sh 8090` and open that port |
| `cannot find frontend/index.html` | You are not in the project root. `cd` into `DSA_Undo_Redo_Editor` first |
| Browser says "site can't be reached" | The server is not running. Start `./run.sh` and keep that terminal open |
| Page shows "The C++ backend is not reachable" | The server stopped. Start `./run.sh` again, then reload the page |
| `matplotlib is not installed` | `pip3 install matplotlib` (or `python3 -m pip install matplotlib`) |
| `externally-managed-environment` when installing matplotlib | `python3 -m venv .venv && source .venv/bin/activate && pip install matplotlib`, then `./benchmark.sh` |
| Graphs missing on the page | Run `./benchmark.sh` once |
| "Invalid input: only plain English letters..." | The editor supports plain ASCII text only (no emoji or accented letters) |

## What is real and what to know
* Tests, benchmark numbers, graphs and web page screenshots in this ZIP were produced by actually running the code (see `docs/Final_Report.pdf`, Section 7 and 8).
* The screenshots were taken in a headless Chromium browser on Linux, not on a Mac. The page itself is plain HTML/CSS/JS and runs the same way in Safari or Chrome on a Mac.
* The code was compiled with g++ 13 on Linux. It uses only standard C++17 and standard POSIX socket calls that macOS also provides, but it has **not** been run on macOS by me. If a compile error appears on your Mac, please copy the first error message.
* Memory figures are estimates: stored entries plus characters stored (allocator overhead ignored).
