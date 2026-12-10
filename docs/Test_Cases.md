# Test Cases

All tests are in `tests/tests.cpp`. Run them with `./test.sh` from the project root. Tests T01 to T28 are run **twice** (once with the snapshot approach and once with the inverse-operation approach) using exactly the same steps and the same expected results. Every check prints its **expected** and **actual** value and is saved in `results/test_results.csv`; the full console output is in `results/test_output.txt`.

**Result of the run included in this project:** 60 test runs, 241 checks, 0 failed (the numbers come from `results/test_output.txt`, produced by `./test.sh`).

"Start" means the editor is created empty unless a starting text is given (set with `resetWithText`, which clears history).

| ID | What is tested | Steps | Expected result |
|----|----------------|-------|-----------------|
| T01 | Insert into empty document | insert(0,"Hello") | text `Hello`, undo stack size 1 |
| T02 | Insert at beginning | start `World`; insert(0,"Hello ") | `Hello World` |
| T03 | Insert at end | start `Hello`; insert(5," World") | `Hello World` |
| T04 | Insert in middle | start `Hello`; insert(2,"XY") | `HeXYllo` |
| T05 | Delete | start `Hello World`; delete(5,6) | `Hello` |
| T06 | Replace | start `Hello World`; replace(6,5,"There") | `Hello There` |
| T07 | Undo insertion | insert "Hello"; undo | `` (empty); undo size 0, redo size 1 |
| T08 | Undo deletion | start `Hello World`; delete(5,6); undo | `Hello World` |
| T09 | Undo replacement | start `Hello World`; replace(6,5,"There"); undo | `Hello World` |
| T10 | Redo insertion | insert; undo; redo | `Hello`; undo size 1, redo size 0 |
| T11 | Redo deletion | delete; undo; redo | `Hello` |
| T12 | Redo replacement | replace; undo; redo | `Hello There` |
| T13 | Undo on empty stack | undo on new editor; insert, undo, undo | both extra undos rejected; text unchanged; redo size stays 1 |
| T14 | Redo on empty stack | redo on new editor; insert then redo | rejected; text `A` unchanged |
| T15 | New edit after undo clears redo | insert A; insert B; undo; insert C; redo | text `AC`; redo size 0 before redo; redo rejected |
| T16 | Invalid positions | start `Hello`; insert(-1), insert(6), delete(5,1), delete(-1,1), replace(5,1), replace(-2,1) | all rejected; text unchanged; undo stack still empty |
| T17 | Empty text | insert(0,""), replace(0,2,"") | both rejected |
| T18 | Zero / negative / too-long length | delete(2,0), delete(2,-3), delete(3,10), replace(0,0,"x"), replace(4,2,"x") | all rejected |
| T19 | Boundary positions | start `abc`; insert(0,"X"); insert(4,"Y"); delete(0,1); delete(3,1); replace(2,1,"Z"); delete(0,3); then 6 undos | `Xabc`, `XabcY`, `abcY`, `abc`, `abZ`, ``; after 6 undos `abc` |
| T20 | Multiple consecutive undos | 5 inserts (a to e); 3 undos | `ab`; undo size 2, redo size 3 |
| T21 | Multiple consecutive redos | 5 inserts; 5 undos; 3 redos | `` then `abc`; undo size 3, redo size 2 |
| T22 | edit-edit-undo-redo-new edit | insert Hello; insert " World"; undo; redo; undo; insert "!"; redo; undo; undo; undo | `Hello World`, `Hello`, `Hello World`, `Hello!`, redo rejected, `Hello`, ``, last undo rejected |
| T23 | Switching implementation | insert, insert, undo; switch to same mode; switch to other mode; edit; undo; switch back | same-mode switch keeps history; real switch keeps text `Hello` and clears both stacks; undo right after switch rejected; new mode works |
| T24 | Edits on an empty document | delete(0,1), replace(0,1,"x"), clear | all rejected |
| T25 | Invalid edit keeps redo | insert A; undo; insert(5,"x"); redo | invalid insert rejected; redo size still 1; redo gives `A` |
| T26 | Clear document undo/redo | start `Hello`; clear; undo; redo | ``, `Hello`, `` |
| T27 | New lines and symbols | insert "line1\nline2"; replace(5,1," & "); undo | length 11; `line1 & line2`; back to `line1\nline2` |
| T28 | Top of each stack | insert "Hi"; insert "!" at 2; undo | snapshot: undo top `Snapshot of 2 chars: "Hi"`, redo top `Snapshot of 3 chars: "Hi!"`; inverse: undo top `DELETE at 2: "!"`, redo top `INSERT at 2: "!"` |
| T29 | Custom Stack class | push 10,20,30; peek; pop x3; pop on empty; clear | LIFO order 30,20,10; empty pop returns default 0; size/clear correct |
| T30 | Memory estimate | 10,000-character text; 5 single-character inserts in each approach | snapshot history >= 50,000 bytes; inverse history < 1,000 bytes; same text |
| T31 | Same script on both approaches | 13 fixed actions (insert, insert, replace, delete, undo, undo, redo, insert, delete, undo, undo, undo, redo) | both end with `The slow brown fox`; undo size 3, redo size 2 |
| T32 | Randomised test vs oracle | 4000 random actions (valid and invalid inserts, deletes, replaces, undos, redos) | after every step: snapshot, inverse and an independent oracle agree on success/failure, text, and stack sizes; 0 disagreements |

## Checking some cases by hand

* **T22** (the assignment's edit-edit-undo-redo-new edit): `Hello` -> `Hello World` -> undo `Hello` -> redo `Hello World` -> undo `Hello` -> new edit `Hello!`. The redo stack is now empty, so redo fails. Two more undos give `Hello` then an empty text.
* **T19**: start `abc` -> `Xabc` -> `XabcY` -> `abcY` -> `abc` -> `abZ` -> `` (six edits). Six undos walk back through the same texts in reverse order to `abc`.

## What the tests do not prove

They test ASCII text only and one editor at a time. The random test is deterministic (fixed seed), so it checks the same 4000 actions every run. I also checked that the test suite really detects bugs: when I deliberately broke the code (for example, forgetting to clear redo after an edit, or not swapping texts when reversing a replace), `./test.sh` reported failures and returned a failure status.
