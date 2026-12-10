# Algorithm Design: Undo History for a Text Editor Using Stacks

**Student:** Ashish Gupta | **Roll No.:** 150096725084 | **Cohort:** Jeff Beos
**Programme:** BTech Computer Science Engineering, Second Year, Semester 3
**University:** ITM Skills University, School of Future Tech
**Subject:** Data Structures and Algorithm II | **Case Study:** 3 | **Topic:** Stacks

---

## 1. Problem definition

A text editor must be able to reverse the most recent actions in **last-in-first-out (LIFO)** order (undo) and to bring back actions that were just undone (redo). We model the editor's text and its history, and we compare two ways of storing the history:

* **A. Snapshot-based:** save a complete copy of the document before every edit.
* **B. Inverse-operation-based:** save only the small operation that reverses the edit.

Both use two stacks: an **undo stack** and a **redo stack**.

## 2. Objectives

1. Design stack-based undo/redo for insert, delete and replace.
2. Implement both approaches so they give identical document text for identical valid actions.
3. Compare correctness, runtime, auxiliary memory, edge-case behaviour and implementation complexity.
4. Support a recommendation with measured evidence (`results/results.csv`).

## 3. Assumptions

| # | Assumption |
|---|-----------|
| 1 | The document is a plain ASCII string; one byte is one character. New lines count as one character. |
| 2 | Positions start at 0. Insert accepts `0..n` (n = current length). Delete/replace accept `0..n-1`. |
| 3 | Delete and replace need length >= 1 and must not run past the end of the text. |
| 4 | Inserted text and replacement text must not be empty (an empty replacement is just a delete). |
| 5 | An **invalid** edit is rejected before anything changes: it does not touch the document, the undo stack or the redo stack. |
| 6 | "Clear document" is one delete of the whole text, so it can be undone. |
| 7 | Switching approach keeps the text but **clears all four history stacks** (the two histories use different formats). |
| 8 | Only one user and one editor; no multi-threading. |

**Invalid inputs / errors:** wrong position, wrong length, empty text, empty document, empty undo or redo stack. Each returns `ok = false` and a message. Nothing crashes. (The web backend additionally rejects non-numbers, non-ASCII text and very long text.)

## 4. The Stack

`src/stack.h` is our own `Stack<T>` built on `std::vector<T>`.

| Function | What it does | Time |
|----------|--------------|------|
| `push(x)` | `push_back` at the end of the vector (the TOP) | O(1) amortized* |
| `pop()` | copy the last item, `pop_back`, return it | O(1)* |
| `peek()` | return a copy of the last item | O(1)* |
| `isEmpty()`, `size()` | ask the vector | O(1) |
| `clear()` | remove all items | O(h), h = items stored |

\* "O(1)" is for the vector work. Copying the item itself costs O(size of the item). For `Stack<string>` holding a document of n characters, push/pop/peek cost O(n) because the string is copied. For small items (an `Operation` with short text) the copy is small.

**Why a vector?** We only add and remove at one end, and a vector's end is exactly that. The vector owns its memory, so we never use `new`/`delete`. **LIFO** follows because the only way in or out is the end: the newest item is always the first one popped.

## 5. Approach A: Snapshot

### Data
`Stack<string> undoSnapshots, redoSnapshots`. Each entry is a complete copy of the document.

### Pseudocode
```
EDIT(operation):                      // insert, delete or replace, after validation
    undoSnapshots.push(document)      // 1. save a full copy
    apply operation to document       // 2. do the edit
    redoSnapshots.clear()             // 3. a new edit erases the redo future

UNDO():
    if undoSnapshots is empty: report error, stop
    redoSnapshots.push(document)      // keep the current text for redo
    document = undoSnapshots.pop()    // restore the most recent snapshot

REDO():
    if redoSnapshots is empty: report error, stop
    undoSnapshots.push(document)      // keep the current text for undo
    document = redoSnapshots.pop()    // restore the snapshot from redo
```

## 6. Approach B: Inverse operation

### Data
```
Operation { type: INSERT | DELETE | REPLACE, position, text, newText }
Stack<Operation> undoOps, redoOps
```
Meaning of an operation: INSERT puts `text` at `position`; DELETE removes the characters of `text` at `position`; REPLACE changes `text` (now in the document) into `newText` at `position`.

| Edit the user did | Inverse operation stored on the undo stack |
|-------------------|--------------------------------------------|
| insert `t` at `p` | DELETE `t` at `p` |
| delete `t` at `p` | INSERT `t` at `p` (we remember `t` before deleting) |
| replace `old` by `new` at `p` | REPLACE `new` -> `old` at `p` |

`reverse(op)` is symmetric: INSERT <-> DELETE (same position and text) and REPLACE swaps `text` and `newText`. So `reverse(reverse(op)) = op`.

### Pseudocode
```
EDIT(operation):
    apply operation to document
    undoOps.push(inverse of operation)     // small: only position + text
    redoOps.clear()

UNDO():
    if undoOps is empty: report error, stop
    op   = undoOps.pop()                   // 1. retrieve the inverse operation
    back = reverse(op)                     // 2. its reverse, for redo
    apply(op)                              // 3. apply the inverse operation
    redoOps.push(back)

REDO():
    if redoOps is empty: report error, stop
    op   = redoOps.pop()                   // 1. retrieve the redo operation
    back = reverse(op)                     // 2. its inverse, for undo
    apply(op)                              // 3. apply the operation
    undoOps.push(back)
```

## 7. Dry run (verified by running the real program)

Actions: `insert(0,"Hello")`, `insert(5," World")`, `replace(6,5,"There")`, `undo`, `undo`, `redo`, then a **new edit** `insert(11,"!")`. Stack tops are on the left.

| Step | Document | Snapshot undo stack | Snapshot redo stack | Inverse undo stack | Inverse redo stack |
|------|----------|--------------------|--------------------|--------------------|--------------------|
| 1 insert "Hello" | `Hello` | `""` | (empty) | DEL@0 "Hello" | (empty) |
| 2 insert " World" | `Hello World` | `Hello`, `""` | (empty) | DEL@5 " World", DEL@0 "Hello" | (empty) |
| 3 replace "World"->"There" | `Hello There` | `Hello World`, `Hello`, `""` | (empty) | REP@6 "There"->"World", DEL@5, DEL@0 | (empty) |
| 4 undo | `Hello World` | `Hello`, `""` | `Hello There` | DEL@5, DEL@0 | REP@6 "World"->"There" |
| 5 undo | `Hello` | `""` | `Hello World`, `Hello There` | DEL@0 | INS@5 " World", REP@6 |
| 6 redo | `Hello World` | `Hello`, `""` | `Hello There` | DEL@5, DEL@0 | REP@6 |
| 7 **new edit** insert "!" | `Hello World!` | `Hello World`, `Hello`, `""` | **(cleared)** | DEL@11 "!", DEL@5, DEL@0 | **(cleared)** |

Both approaches end with the same text.

## 8. Why a new edit clears the redo stack

Redo entries describe a *future* that follows from the current text. A new edit starts a different future. Example: `Hello` -> insert `" World"` -> undo -> insert `"!"` gives `Hello!`. If redo were kept:

* **Snapshot** redo would restore `Hello World` and silently throw away the `!`.
* **Inverse** redo would insert `" World"` at position 5 and give `Hello World!`, a text that never existed in the history.

The two approaches would even disagree. Clearing redo keeps one single timeline and keeps both approaches identical.

## 9. Correctness reasoning

Think of the history as a timeline of document states `T0, T1, ..., Tm` with the current state `Tc`.

**Invariant:** the undo stack holds the way back to `T(c-1)`, `T(c-2)`, ..., `T0` with the nearest on top; the redo stack holds the way forward to `T(c+1)`, ..., `Tm` with the nearest on top.

* **Edit** moves to a brand-new state and pushes the way back to `Tc`; clearing redo makes the future empty. The invariant holds again.
* **Undo** pops the nearest way back and pushes the way forward (current state or the reversed operation) on redo.
* **Redo** is the mirror of undo.

**Snapshot:** the "way back" is the saved copy itself, so restoring it gives exactly `T(c-1)`.

**Inverse:** an entry is only applied to the *exact* text it was made for. This is guaranteed by LIFO order: before the entry on top is used, everything that happened after it has already been undone, so the text is the one the operation was created for and its position is valid. For each type, applying the inverse right after the edit gives back the old text:
* insert `t` at `p`, then delete `t` at `p` -> original;
* delete `t` at `p`, then insert `t` at `p` -> original;
* replace `old` by `new` at `p`, then replace `new` by `old` at `p` -> original.

**Evidence, not only argument:** test T32 runs 4000 random actions (valid and invalid) on both approaches and compares them with an independent oracle after every single step; there were 0 disagreements (`results/test_output.txt`).

## 10. Complexity (for the actual implementation)

Let **n** = length of the document, **k** = number of characters in the text of one edit (inserted/deleted/replaced), **r** = entries in the redo stack when a new edit clears it, **E** = number of edits kept in history.

| Operation | Snapshot time | Inverse-operation time |
|-----------|---------------|------------------------|
| Edit | O(n) copy snapshot + O(n) string shift + O(r) clear = **O(n + r)** | O(n) string shift + O(k) store + O(r) clear = **O(n + k + r)** |
| Undo | O(n) (copy current text to redo, copy snapshot back) | O(n + k) (build reverse, apply, push) |
| Redo | O(n) | O(n + k) |

| Space | Snapshot | Inverse-operation |
|-------|----------|-------------------|
| One history entry | O(n) | O(k) |
| Whole history | **O(E * n)** | **O(sum of k) = O(E * k)** |

Notes (so we do not wrongly claim O(1)):
* Stack push/pop are O(1) for the vector, but copying a stored string costs O(its length).
* `std::string::insert/erase/replace` shift characters, so they are O(n) in the worst case in **both** approaches. The inverse approach does **not** make the edit itself cheaper; it makes the *history* cheaper.
* Clearing r redo entries costs O(r); each entry is cleared at most once, so over a long session this is paid for by the edits/undos that created them.
* Worst case for inverse storage: deleting or clearing a huge text stores that huge text (k = n), so that single entry is as large as a snapshot.
* Our memory numbers are *estimates*: entry size + characters stored (allocator overhead ignored).

## 11. Measured evidence (from `results/results.csv`)

Median of 5 runs; same random edits for both approaches; every run was correct.

| Document size | Edits | Snapshot total ms | Inverse total ms | Snapshot undo-stack bytes | Inverse undo-stack bytes |
|---------------|-------|-------------------|------------------|---------------------------|--------------------------|
| 100 | 100 | 0.0243 | 0.0445 | 19,655 | 7,716 |
| 1,000 | 100 | 0.0356 | 0.0457 | 109,655 | 7,716 |
| 10,000 | 100 | 0.1575 | 0.0562 | 1,009,655 | 7,716 |
| 100,000 | 100 | 3.713 | 0.291 | 10,009,655 | 7,716 |
| 1,000,000 | 100 | 61.43 | 5.343 | 100,009,655 | 7,716 |

Trends: snapshot memory grows with **document size x number of edits**; inverse memory depends only on the edit sizes (identical 7,716 bytes for every document size). For very small documents (100 to 1,000 characters) snapshot was slightly faster in our run, because it just copies a short string, while the inverse approach builds and applies operation objects. The crossover is between 1,000 and 10,000 characters.

Limitations: one computer, one kind of random edit (40% insert, 30% delete, 30% replace, 1 to 5 characters), times below about 0.1 ms are close to timer noise, memory is an estimate, ASCII only.

## 12. Edge cases and how each approach handles them

| Edge case | Handling (same in both approaches) |
|-----------|-------------------------------------|
| Undo or redo with an empty stack | Rejected with a message; text and stacks unchanged (T13, T14) |
| Invalid position (negative, too large) | Rejected before any change (T16) |
| Empty insert/replacement text | Rejected (T17) |
| Zero, negative or too-long deletion length | Rejected (T18) |
| Edit on an empty document | Rejected with "document is empty" (T24) |
| Position 0 and position = length | Accepted for insert; delete/replace allowed at first and last character (T19) |
| New edit after undo | Redo stack cleared (T15, T22) |
| Invalid edit after undo | Redo stack kept: invalid edits change nothing (T25) |
| Many undos / many redos in a row | Work in strict LIFO order (T20, T21) |
| Switching approach | Text kept, history cleared (T23) |
| New lines and symbols | Treated as ordinary characters (T27) |

## 13. Comparison

| Criterion | Snapshot | Inverse operation |
|-----------|----------|-------------------|
| Correctness | Easiest to prove: restore a saved copy | Needs correct inverse and valid positions; proven by LIFO order and tested |
| Runtime (small documents) | Equal or slightly faster in our run | Slightly slower (builds/applies operations) |
| Runtime (large documents) | Slower: copies the whole text on every edit and undo | Faster: edit and undo cost mostly the string shift |
| Auxiliary memory | O(E * n): can reach hundreds of MB | O(sum of k): a few KB in our tests |
| Implementation complexity | Very simple (about 10 lines per path) | More code: operation type, reverse function, apply function |
| Suitable document size | Short notes, forms | Large documents and long sessions |

## 14. Final recommendation

* For a real text editor, or any document that can become large, use the **inverse-operation** approach: its history memory does not grow with document size, and it was clearly faster for 10,000+ characters.
* For short documents or a quick, easy-to-verify implementation, the **snapshot** approach is perfectly fine and has less code to get wrong.
* Trade-off to remember: inverse operations are more complex and must be correct for every operation type; a very large deletion stores the deleted text, so one entry can still be large.
