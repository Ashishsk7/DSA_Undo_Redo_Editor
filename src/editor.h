// editor.h
// ---------------------------------------------------------------
// TextEditor: a tiny text editor whose undo/redo can work in TWO ways.
//
//   A. SNAPSHOT_MODE : before each edit we save a full copy of the
//                      document on the undo stack.
//   B. INVERSE_MODE  : after each edit we save only the small
//                      "inverse operation" that reverses that edit.
//
// Both modes have the SAME public functions and must give the SAME
// document text after the same valid actions.
//
// Positions are counted from 0 (0 = before the first character).
// The editor works with plain single-byte (ASCII) text.
// ---------------------------------------------------------------
#ifndef EDITOR_H
#define EDITOR_H

#include <string>
#include <vector>
#include "stack.h"

// Which of the two algorithms is currently used.
enum EditorMode {
    SNAPSHOT_MODE = 0,
    INVERSE_MODE = 1
};

// The three kinds of operation an editor can do.
enum OperationType {
    OP_INSERT = 0,
    OP_DELETE = 1,
    OP_REPLACE = 2
};

// One operation. Used by the inverse-operation approach.
//   OP_INSERT : insert `text` at `position`
//   OP_DELETE : delete the characters of `text` that start at `position`
//               (text.size() tells how many characters to delete)
//   OP_REPLACE: at `position`, the document currently contains `text`;
//               replace it by `newText`
struct Operation {
    OperationType type;
    int position;
    std::string text;
    std::string newText;   // only used by OP_REPLACE
};

// The answer of every editor action: did it work, and a short message.
struct EditResult {
    bool ok;
    std::string message;
};

class TextEditor {
private:
    std::string document;      // the current text

    EditorMode mode;           // which algorithm is active

    // History for approach A (snapshots): whole copies of the document
    Stack<std::string> undoSnapshots;
    Stack<std::string> redoSnapshots;

    // History for approach B (inverse operations)
    Stack<Operation> undoOps;
    Stack<Operation> redoOps;

    // ---- validation helpers (shared by both approaches) ----
    EditResult checkInsert(int position, const std::string &text) const;
    EditResult checkDelete(int position, int length) const;
    EditResult checkReplace(int position, int length,
                            const std::string &newText) const;

    // ---- approach B helpers ----
    void applyOperation(const Operation &op);
    Operation reverseOperation(const Operation &op) const;

    // ---- the real edit work for each approach ----
    void insertSnapshot(int position, const std::string &text);
    void deleteSnapshot(int position, int length);
    void replaceSnapshot(int position, int length, const std::string &newText);

    void insertInverse(int position, const std::string &text);
    void deleteInverse(int position, int length);
    void replaceInverse(int position, int length, const std::string &newText);

    EditResult undoSnapshot();
    EditResult redoSnapshot();
    EditResult undoInverse();
    EditResult redoInverse();

public:
    TextEditor(EditorMode startMode = SNAPSHOT_MODE);

    // ---- editing actions ----
    EditResult insertText(int position, const std::string &text);
    EditResult deleteText(int position, int length);
    EditResult replaceText(int position, int length, const std::string &newText);
    EditResult clearDocument();   // deletes the whole text (can be undone)

    // ---- history actions ----
    EditResult undo();
    EditResult redo();

    // ---- switching algorithm ----
    // Keeps the document text, but CLEARS all undo/redo history,
    // because the two approaches store history in different formats.
    EditResult setMode(EditorMode newMode);

    // Replace the whole document and clear the history
    // (used by the benchmark to prepare a starting text).
    void resetWithText(const std::string &text);

    // ---- information (read only) ----
    EditorMode getMode() const;
    std::string getModeName() const;
    std::string getDocument() const;
    int getLength() const;
    int getUndoCount() const;
    int getRedoCount() const;

    // Short text for each history item, TOP of the stack first.
    std::vector<std::string> getUndoDescriptions() const;
    std::vector<std::string> getRedoDescriptions() const;

    // Estimated bytes used by the history of the CURRENT mode.
    // = size of every stored entry + the characters it holds.
    long long getUndoMemoryBytes() const;
    long long getRedoMemoryBytes() const;
};

#endif
