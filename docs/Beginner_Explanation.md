# Beginner Explanation and Viva Guide

Read this from top to bottom once. Part A explains the ideas from zero. Part B explains every important file and function. Part C has 35 likely viva questions with short answers.

---

# Part A: The ideas from zero

## 1. What is programming?
Writing step-by-step instructions that a computer follows. The computer does exactly what the instructions say, nothing more.

## 2. What is C++?
A programming language. We write instructions in C++ text files, and a program called a **compiler** (`g++`) turns them into a program the computer can run.

## 3. What is a variable?
A named box that stores a value. `int position = 5;` makes a box called `position` that holds the whole number 5. `string text = "Hello";` makes a box that holds text.

## 4. What is a function?
A named block of instructions you can use again. It can take **inputs** (parameters) and give back an **output** (return value).
```cpp
int add(int a, int b) { return a + b; }   // inputs a and b, output a+b
```

## 5. What is a loop?
A way to repeat instructions. `for (int i = 0; i < 5; i++) { ... }` runs the inside 5 times (i = 0, 1, 2, 3, 4). `while (condition) { ... }` repeats as long as the condition is true.

## 6. What is a condition?
A question with a yes/no answer used to choose what to do: `if (stack.isEmpty()) { ... } else { ... }`.

## 7. What is a string?
Text stored as a row of characters. `"Hello"` has characters at positions 0 to 4: H=0, e=1, l=2, l=3, o=4. Useful string functions we use: `insert`, `erase`, `replace`, `substr` (copy a piece), `size` (length).

## 8. What is a vector?
A list that can grow. `vector<int> v; v.push_back(7);` adds 7 at the end. `v.pop_back();` removes the last item. `v.back()` reads the last item. The vector looks after its own memory.

## 9. What is a structure (struct)?
A way to group several values into one item. Our `Operation` groups four values: `type`, `position`, `text`, `newText`.

## 10. What is a class?
A struct that also contains functions, and can hide its data. `TextEditor` is a class: it holds the document and the stacks (private data) and offers functions like `insertText` and `undo` (public functions). The outside world uses the functions; it cannot change the stacks directly.

## 11. What is a data structure?
A way of organising data so that some operations are easy and fast. Examples: array, vector, stack, queue.

## 12. What is an algorithm?
A clear step-by-step method to solve a problem. Our two algorithms: the snapshot method and the inverse-operation method.

## 13. What is a stack?
A pile where you only touch the **top**. Like a pile of plates: you put a plate on top and take a plate from the top.

## 14. What is LIFO?
**Last In, First Out.** The last item put in is the first item taken out. Undo needs exactly this: the most recent edit must be undone first.

## 15. What are push, pop, peek and isEmpty?
* **push(x):** put x on top.
* **pop():** remove the top item and give it back.
* **peek():** look at the top item without removing it.
* **isEmpty():** is the stack empty? (Check this before popping.)

## 16. How does snapshot undo work?
Before each edit we save a **full copy** of the whole document on the undo stack. Undo = put the current text on the redo stack, then take the top copy from the undo stack and make it the document. Simple, but each copy uses as much memory as the document.

## 17. How does inverse-operation undo work?
After each edit we save only **how to reverse it**:
* you inserted "abc" at 5 -> save "delete 3 characters at 5";
* you deleted "abc" at 5 -> save "insert abc at 5";
* you replaced "old" with "new" at 5 -> save "replace new with old at 5".
Undo = take the top operation, apply it, and save its reverse on the redo stack.

## 18. How does redo work?
Redo is undo in the opposite direction. When you undo, the thing you undid goes onto the **redo stack**. Redo takes it back from the redo stack, applies it, and puts the matching undo information back on the undo stack.

## 19. Why do we need two stacks?
One stack remembers how to go **back** (undo). The second remembers how to go **forward** (redo). When you undo, the item moves from the first stack to the second. When you redo, it moves back. A new edit clears the redo stack because the old "future" no longer matches the text.

## 20. What are time and space complexity?
* **Time complexity:** how the running time grows when the input gets bigger. O(1) = does not grow; O(n) = grows in step with n.
* **Space complexity:** how the memory use grows.
Here **n** is the document length. Snapshot undo copies the document, so each step is O(n) time and O(n) memory per saved snapshot. Inverse undo stores only the small edit.

## 21. Why did we choose this approach?
The assignment asks for stack-based undo/redo and a comparison of snapshots with inverse operations. A stack gives LIFO order for free, a vector is the simplest way to build a stack, and having both methods behind the same functions lets us test and measure them fairly.

---

# Part B: The files and functions

## Project map
```
src/stack.h        the Stack class (our own, vector inside)
src/editor.h       declares TextEditor, Operation, EditResult
src/editor.cpp     the real algorithms (snapshot + inverse)
src/main.cpp       console menu program
backend/server.cpp tiny web server: HTTP <-> TextEditor
frontend/*         the web page (display only)
tests/tests.cpp    automated tests
benchmark/*        measures speed and memory, draws graphs
```
**Learning order:** `stack.h` -> `editor.h` -> `editor.cpp` -> `main.cpp` -> `tests.cpp`. The backend and frontend are extras for the web demo.

## B1. `src/stack.h`  (DSA concept: stack, LIFO)

| Function | Purpose | Input | Output | How it works |
|----------|---------|-------|--------|--------------|
| `push(value)` | put an item on top | the item | nothing | `items.push_back(value)`: adds at the vector's end |
| `pop()` | remove and return the top | none | the top item (a default empty item if the stack is empty) | copy `items.back()`, `items.pop_back()`, return the copy |
| `peek()` | look at the top | none | copy of the top item | returns `items.back()` without removing |
| `isEmpty()` | is it empty? | none | true/false | `items.empty()` |
| `size()` | how many items | none | whole number | `items.size()` |
| `clear()` | remove everything | none | nothing | `items.clear()` |
| `getAt(i)` | read item i from the bottom | index | the item | only used to show the stack on the page and to count memory; does not change the stack |

Why a vector: we only ever use the end of it, so adding and removing is fast and the vector manages memory for us (no `new`/`delete`). The end of the vector is the **top** of the stack, so the newest item is always removed first: LIFO.

## B2. `src/editor.h`
* `enum EditorMode { SNAPSHOT_MODE, INVERSE_MODE }`: which algorithm is active.
* `enum OperationType { OP_INSERT, OP_DELETE, OP_REPLACE }`.
* `struct Operation`: `type`, `position`, `text`, `newText`. This is the item stored on the inverse stacks.
* `struct EditResult { bool ok; string message; }`: every action returns this: did it work, and why/why not.
* `class TextEditor`: private part = the document and **four stacks** (`undoSnapshots`, `redoSnapshots`, `undoOps`, `redoOps`); public part = the functions the program uses.

## B3. `src/editor.cpp`, in reading order

**Helper functions**
* `shortText(text)`: shortens text to 24 characters and shows new lines as `\n`, so history lines fit on screen.
* `describeOperation(op)`: builds a readable line like `DELETE at 5: " World"`.

**Validation** (same rules for both approaches; run **before** anything changes)
* `checkInsert(position, text)`: rejects empty text and positions outside `0..length`.
* `checkDelete(position, length)`: rejects an empty document, length < 1, a position outside `0..length-1`, and a length that runs past the end.
* `checkReplace(position, length, newText)`: same as delete, plus rejects empty replacement text.
Why validate first: an invalid edit must never put anything on a stack, or undo would later "undo" something that never happened.

**Approach A: snapshot**
* `insertSnapshot / deleteSnapshot / replaceSnapshot`: (1) `undoSnapshots.push(document)` saves a full copy, (2) change the document, (3) `redoSnapshots.clear()`.
* `undoSnapshot()`: if the undo stack is empty, return an error. Otherwise push the current document on the redo stack, then `document = undoSnapshots.pop()`.
* `redoSnapshot()`: the mirror image.
DSA concept: stack of full states; undo/redo = move one item between two stacks.

**Approach B: inverse operation**
* `applyOperation(op)`: performs an operation on the document: insert, erase, or replace.
* `reverseOperation(op)`: returns the opposite operation: INSERT becomes DELETE, DELETE becomes INSERT, REPLACE swaps old and new text.
* `insertInverse(position, text)`: insert the text, push `DELETE(position, text)` on the undo stack, clear redo.
* `deleteInverse(position, length)`: first copy the text to be removed (`substr`), erase it, push `INSERT(position, removedText)`, clear redo.
* `replaceInverse(position, length, newText)`: copy the old text, replace it, push `REPLACE(newText -> oldText)`, clear redo.
* `undoInverse()`: pop the operation, build its reverse, apply the operation, push the reverse on the redo stack.
* `redoInverse()`: the mirror image (pop from redo, build the reverse, apply, push on undo).

**Public functions** (validate -> choose A or B)
* `insertText`, `deleteText`, `replaceText`: validate; if bad, return the error; otherwise call the A or B function depending on `mode`.
* `clearDocument()`: deletes the whole text through `deleteText`, so it can be undone.
* `undo()`, `redo()`: choose A or B.
* `setMode(newMode)`: changes approach; keeps the text; clears all four stacks (different formats).
* `resetWithText(text)`: sets the text and clears history (used by tests and benchmark).
* `getDocument`, `getLength`, `getUndoCount`, `getRedoCount`, `getModeName`: read-only information.
* `getUndoDescriptions / getRedoDescriptions`: text lines for each stack, **top first**; the web page shows them.
* `getUndoMemoryBytes / getRedoMemoryBytes`: estimate of the memory the stored entries use (size of the entry + characters stored).

## B4. `src/main.cpp` (console program)
* `readNumber(question, number)`: asks for a whole number; returns false if the user typed something else.
* `readText(question)`: reads a line; typing `\n` makes a new line.
* `showResult(result)`: prints `[OK]` or `[ERROR]` with the message.
* `showState(editor)`: prints approach, document, both stacks (TOP marked) and memory.
* `main()`: loop: show menu, read choice, call the editor function, show the state. It contains **no** undo/redo logic.

## B5. `tests/tests.cpp`
* `record / expectText / expectNumber / expectBool`: compare expected and actual, print PASS/FAIL, save to CSV.
* `runModeTest`: runs one test twice (snapshot, then inverse).
* `t01 ... t32`: the tests (see `docs/Test_Cases.md`).
* `t32` uses an independent **oracle**: a simple list of all states with a pointer; it is a third, separate way to compute the expected answer.

## B6. `backend/server.cpp` (web demo only)
It opens a network port on your own computer. For each request it either sends a web page file or calls a `TextEditor` function and returns the result as **JSON** (a text format for data). Important functions: `parseForm` (read `position=5&text=Hi`), `jsonString` (make text safe inside JSON), `stateJson` (build the answer), `handleApi` (one branch per button), `handleFile` (send page files safely), `main` (open the port and loop). The JavaScript page never edits text or manages history: it only sends requests and shows the answers.

## B7. `benchmark/benchmark.cpp`
For each document size and number of edits: do the random edits, undo them all, redo them all, time each part with `chrono`, read the history memory, and check correctness. Writes `results/results.csv`. `generate_graphs.py` turns the CSV into the PNG graphs.

---

# Part C: 35 viva questions and short answers

1. **What is the problem?** Reverse the latest editor actions in last-in-first-out order (undo) and re-apply undone actions (redo).
2. **Why a stack?** Undo must reverse the *most recent* action first. That is LIFO, which is what a stack gives.
3. **What is LIFO?** Last In, First Out: the newest item is removed first.
4. **Why two stacks?** One for undo (going back), one for redo (going forward). Undo moves an item from one to the other; redo moves it back.
5. **Why did you use a vector inside your Stack?** We only add and remove at one end; a vector does that quickly and manages its own memory, so we avoid `new`/`delete`.
6. **Why not `std::stack`?** The project requires us to implement our own stack to show that we understand it.
7. **What are the stack operations and their time?** `push`, `pop`, `peek`, `isEmpty`, `size` are O(1) for the vector; `clear` is O(number of items). Copying a big stored string costs O(its length).
8. **Which end of the vector is the top?** The end (`back`). `items[0]` is the bottom.
9. **What happens if you pop an empty stack?** It returns a default empty item instead of crashing; the editor checks `isEmpty()` first and reports "Nothing to undo".
10. **Explain the snapshot approach.** Before every edit, save a full copy of the document on the undo stack. Undo restores the latest copy.
11. **Explain the inverse-operation approach.** After every edit, save only the operation that reverses it (insert<->delete, replace back).
12. **What do you store for a delete?** The deleted text and its position, as an INSERT operation. We must copy the text *before* erasing it.
13. **What do you store for a replace?** Position, the new text now in the document, and the old text, as `REPLACE new -> old`.
14. **How does undo work in snapshot mode?** Push the current text on redo, pop the undo stack and make that the document.
15. **How does undo work in inverse mode?** Pop the inverse operation, build its reverse for redo, apply the inverse operation, push the reverse on redo.
16. **How does redo work?** Same as undo in the opposite direction: take from redo, apply, keep the opposite on undo.
17. **Why does a new edit clear the redo stack?** The redo entries belong to a future that no longer matches the text. Keeping them gives wrong or inconsistent results: snapshot redo would lose the new edit, inverse redo would apply at wrong positions, and the two approaches would disagree.
18. **Why validate before changing anything?** So an invalid edit never reaches the stacks; otherwise undo would undo something that never happened.
19. **What happens when you switch approach?** The text stays; all four stacks are cleared, because snapshots and operations are different formats and cannot be converted into each other.
20. **Time complexity of an edit in snapshot mode?** O(n + r): copy n characters, shift O(n) in the string, clear r redo entries.
21. **Time complexity of an edit in inverse mode?** O(n + k + r): string shift O(n), storing k characters, clearing r entries.
22. **Time of undo/redo?** Snapshot O(n); inverse O(n + k), where k is the size of the edit text.
23. **Space complexity?** Snapshot O(E*n) for E edits; inverse O(sum of the edit sizes). 
24. **Is inverse undo O(1)?** No. The string insert/erase shifts characters, so it is O(n) in the worst case. It is cheaper than snapshot because it avoids copying the whole document into history.
25. **When is inverse storage as large as a snapshot?** When one edit deletes or replaces a huge piece (for example "Clear document" of a 1,000,000-character text).
26. **What did your experiments show?** Snapshot memory grows with document size x edits (about 100 MB for 1,000,000 characters and 100 edits) while inverse stayed at 7,716 bytes. Runtime: inverse was about 11.5 times faster at 1,000,000 characters; for 100 to 1,000 characters snapshot was slightly faster.
27. **Why was snapshot faster for tiny documents?** Copying a short string is very cheap, while the inverse method builds and applies operation objects; at this scale both take microseconds.
28. **How do you know both approaches are correct?** 241 test checks pass; both approaches produce the same text in every test; a 4000-step random test compares both with an independent oracle after every step; the benchmark checks undo-all and redo-all.
29. **How do you know the tests can find bugs?** I deliberately broke the code (forgot to clear redo; did not swap texts for a replace reversal) and `./test.sh` failed and returned an error status.
30. **How does the webpage use your C++ code?** JavaScript sends HTTP requests to `server.cpp`, which calls `TextEditor`. The C++ returns JSON; the page only displays it. JavaScript has no undo/redo logic.
31. **How were the memory numbers measured?** By adding up the size of every stored entry plus the characters inside it, from the real stacks. It is an estimate: allocator overhead is ignored.
32. **What are the limitations?** ASCII text only; one computer; one kind of random edit; very small times are close to timer noise; one user; memory is an estimate.
33. **Which approach do you recommend?** Inverse operations for large documents or long histories; snapshots for short documents because the code is simpler.
34. **What edge cases did you test?** Empty stacks, invalid positions, empty text, zero or too-long deletion length, empty document, boundary positions, many undos/redos, new edit after undo, switching approach, new lines.
35. **What would you improve next?** Merge consecutive typed characters into one undo step, limit the history size, support Unicode, and store only the changed part of the text (a diff) instead of a full snapshot.

---

# How to explain the project in 60 seconds
"An editor needs undo and redo. Undo must reverse the newest action first, so I used stacks (LIFO): an undo stack and a redo stack. I wrote my own stack on top of a vector. I implemented two ways to fill them: the snapshot method saves a full copy of the document before every edit; the inverse-operation method saves only the small operation that reverses the edit. Both give identical text, which I checked with 241 test checks and a random test against an oracle. In my benchmark, snapshots used about 100 MB at 1,000,000 characters and 100 edits, while inverse operations used under 8 KB and were about 11 times faster. For large documents I recommend inverse operations; for short documents the simpler snapshot method is fine."
