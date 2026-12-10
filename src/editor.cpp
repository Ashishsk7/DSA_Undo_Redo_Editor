// editor.cpp
// ---------------------------------------------------------------
// The real work of the project: editing + undo/redo with two stacks.
//
// Read this file in this order:
//   1. validation   (check the user's input first)
//   2. approach A   (snapshot functions)
//   3. approach B   (inverse-operation functions)
//   4. the public functions that choose between A and B
// ---------------------------------------------------------------
#include "editor.h"

using namespace std;

// ================================================================
//  Small helper: shorten a text so it fits on one line in the
//  history list. New lines are shown as \n and long text ends in ...
// ================================================================
static string shortText(const string &text) {
    string result = "";
    for (int i = 0; i < (int)text.size(); i++) {
        if (i == 24) {            // stop after 24 characters
            result += "...";
            break;
        }
        if (text[i] == '\n') {
            result += "\\n";
        } else {
            result += text[i];
        }
    }
    return result;
}

static string describeOperation(const Operation &op) {
    if (op.type == OP_INSERT) {
        return "INSERT at " + to_string(op.position) + ": \"" + shortText(op.text) + "\"";
    }
    if (op.type == OP_DELETE) {
        return "DELETE at " + to_string(op.position) + ": \"" + shortText(op.text) + "\"";
    }
    return "REPLACE at " + to_string(op.position) + ": \"" + shortText(op.text) +
           "\" -> \"" + shortText(op.newText) + "\"";
}

// ================================================================
//  Constructor
// ================================================================
TextEditor::TextEditor(EditorMode startMode) {
    document = "";
    mode = startMode;
}

// ================================================================
//  1. VALIDATION  (the same rules for both approaches)
//  If an edit is invalid we reject it BEFORE touching the document
//  or the history, so a bad input can never damage the stacks.
// ================================================================
EditResult TextEditor::checkInsert(int position, const string &text) const {
    if (text.empty()) {
        return {false, "Invalid input: the text to insert is empty."};
    }
    int length = (int)document.size();
    if (position < 0 || position > length) {
        return {false, "Invalid position " + to_string(position) +
                       ": for insert it must be between 0 and " + to_string(length) + "."};
    }
    return {true, "OK"};
}

EditResult TextEditor::checkDelete(int position, int length) const {
    int docLength = (int)document.size();
    if (docLength == 0) {
        return {false, "The document is empty: there is nothing to delete."};
    }
    if (length <= 0) {
        return {false, "Invalid length " + to_string(length) +
                       ": the number of characters to delete must be at least 1."};
    }
    if (position < 0 || position >= docLength) {
        return {false, "Invalid position " + to_string(position) +
                       ": it must be between 0 and " + to_string(docLength - 1) + "."};
    }
    if (length > docLength - position) {
        return {false, "Invalid length " + to_string(length) +
                       ": only " + to_string(docLength - position) +
                       " character(s) exist from position " + to_string(position) + "."};
    }
    return {true, "OK"};
}

EditResult TextEditor::checkReplace(int position, int length, const string &newText) const {
    EditResult deleteCheck = checkDelete(position, length);   // same rules for the old part
    if (!deleteCheck.ok) {
        // change the word "delete" in the empty-document message
        if ((int)document.size() == 0) {
            return {false, "The document is empty: there is nothing to replace."};
        }
        return deleteCheck;
    }
    if (newText.empty()) {
        return {false, "Invalid input: the replacement text is empty (use Delete instead)."};
    }
    return {true, "OK"};
}

// ================================================================
//  2. APPROACH A: SNAPSHOT
//  Idea: before every edit, save a COMPLETE COPY of the document.
//  Undo just restores the most recent copy.
// ================================================================
void TextEditor::insertSnapshot(int position, const string &text) {
    undoSnapshots.push(document);        // 1. save a full copy first
    document.insert(position, text);     // 2. do the edit
    redoSnapshots.clear();               // 3. a new edit erases the redo future
}

void TextEditor::deleteSnapshot(int position, int length) {
    undoSnapshots.push(document);
    document.erase(position, length);
    redoSnapshots.clear();
}

void TextEditor::replaceSnapshot(int position, int length, const string &newText) {
    undoSnapshots.push(document);
    document.replace(position, length, newText);
    redoSnapshots.clear();
}

EditResult TextEditor::undoSnapshot() {
    if (undoSnapshots.isEmpty()) {
        return {false, "Nothing to undo: the undo stack is empty."};
    }
    redoSnapshots.push(document);          // 1. save the CURRENT text for redo
    document = undoSnapshots.pop();        // 2. restore the most recent snapshot
    return {true, "Undo done: the previous snapshot was restored."};
}

EditResult TextEditor::redoSnapshot() {
    if (redoSnapshots.isEmpty()) {
        return {false, "Nothing to redo: the redo stack is empty."};
    }
    undoSnapshots.push(document);          // 1. save the CURRENT text for undo
    document = redoSnapshots.pop();        // 2. restore the snapshot from redo
    return {true, "Redo done: the snapshot from the redo stack was restored."};
}

// ================================================================
//  3. APPROACH B: INVERSE OPERATIONS
//  Idea: do not store the whole document. Store only the small
//  operation that REVERSES the edit:
//     insert  -> inverse is delete  (of the inserted text)
//     delete  -> inverse is insert  (of the deleted text)
//     replace -> inverse is replace (put the old text back)
// ================================================================

// Apply one operation to the document.
void TextEditor::applyOperation(const Operation &op) {
    if (op.type == OP_INSERT) {
        document.insert(op.position, op.text);
    } else if (op.type == OP_DELETE) {
        document.erase(op.position, op.text.size());
    } else {   // OP_REPLACE
        document.replace(op.position, op.text.size(), op.newText);
    }
}

// Build the operation that cancels `op`.
// It is symmetric: reversing twice gives back the original operation.
Operation TextEditor::reverseOperation(const Operation &op) const {
    Operation back;
    back.position = op.position;
    if (op.type == OP_INSERT) {
        back.type = OP_DELETE;
        back.text = op.text;
        back.newText = "";
    } else if (op.type == OP_DELETE) {
        back.type = OP_INSERT;
        back.text = op.text;
        back.newText = "";
    } else {   // OP_REPLACE: swap old and new text
        back.type = OP_REPLACE;
        back.text = op.newText;
        back.newText = op.text;
    }
    return back;
}

void TextEditor::insertInverse(int position, const string &text) {
    document.insert(position, text);                       // 1. do the edit
    Operation inverse = {OP_DELETE, position, text, ""};   // 2. inverse = delete same text
    undoOps.push(inverse);                                 // 3. remember it
    redoOps.clear();                                       // 4. new edit erases redo
}

void TextEditor::deleteInverse(int position, int length) {
    string removed = document.substr(position, length);    // 1. remember the text we remove
    document.erase(position, length);                      // 2. do the edit
    Operation inverse = {OP_INSERT, position, removed, ""};// 3. inverse = insert it back
    undoOps.push(inverse);
    redoOps.clear();
}

void TextEditor::replaceInverse(int position, int length, const string &newText) {
    string oldText = document.substr(position, length);    // 1. remember the old text
    document.replace(position, length, newText);           // 2. do the edit
    // inverse: at the same position, replace newText by oldText
    Operation inverse = {OP_REPLACE, position, newText, oldText};
    undoOps.push(inverse);
    redoOps.clear();
}

EditResult TextEditor::undoInverse() {
    if (undoOps.isEmpty()) {
        return {false, "Nothing to undo: the undo stack is empty."};
    }
    Operation op = undoOps.pop();                  // 1. get the inverse operation
    Operation forAgain = reverseOperation(op);     // 2. build its reverse (for redo)
    applyOperation(op);                            // 3. apply the inverse operation
    redoOps.push(forAgain);                        // 4. keep the reverse on the redo stack
    return {true, "Undo done: " + describeOperation(op) + " was applied."};
}

EditResult TextEditor::redoInverse() {
    if (redoOps.isEmpty()) {
        return {false, "Nothing to redo: the redo stack is empty."};
    }
    Operation op = redoOps.pop();                  // 1. get the redo operation
    Operation forUndo = reverseOperation(op);      // 2. build its inverse (for undo)
    applyOperation(op);                            // 3. apply the operation
    undoOps.push(forUndo);                         // 4. keep the inverse on the undo stack
    return {true, "Redo done: " + describeOperation(op) + " was applied."};
}

// ================================================================
//  4. PUBLIC FUNCTIONS
//  Each one: validate -> choose approach A or B -> report.
// ================================================================
EditResult TextEditor::insertText(int position, const string &text) {
    EditResult check = checkInsert(position, text);
    if (!check.ok) {
        return check;
    }
    if (mode == SNAPSHOT_MODE) {
        insertSnapshot(position, text);
    } else {
        insertInverse(position, text);
    }
    return {true, "Inserted " + to_string(text.size()) + " character(s) at position " +
                  to_string(position) + "."};
}

EditResult TextEditor::deleteText(int position, int length) {
    EditResult check = checkDelete(position, length);
    if (!check.ok) {
        return check;
    }
    if (mode == SNAPSHOT_MODE) {
        deleteSnapshot(position, length);
    } else {
        deleteInverse(position, length);
    }
    return {true, "Deleted " + to_string(length) + " character(s) from position " +
                  to_string(position) + "."};
}

EditResult TextEditor::replaceText(int position, int length, const string &newText) {
    EditResult check = checkReplace(position, length, newText);
    if (!check.ok) {
        return check;
    }
    if (mode == SNAPSHOT_MODE) {
        replaceSnapshot(position, length, newText);
    } else {
        replaceInverse(position, length, newText);
    }
    return {true, "Replaced " + to_string(length) + " character(s) at position " +
                  to_string(position) + " with " + to_string(newText.size()) + " character(s)."};
}

// Clearing is just "delete everything", so it is undoable in both modes.
EditResult TextEditor::clearDocument() {
    if (document.empty()) {
        return {false, "The document is already empty."};
    }
    return deleteText(0, (int)document.size());
}

EditResult TextEditor::undo() {
    if (mode == SNAPSHOT_MODE) {
        return undoSnapshot();
    }
    return undoInverse();
}

EditResult TextEditor::redo() {
    if (mode == SNAPSHOT_MODE) {
        return redoSnapshot();
    }
    return redoInverse();
}

// Switching algorithm: keep the text, clear every stack.
// Why clear? Snapshots and operations are different kinds of history.
// Old snapshots cannot be used by approach B and old operations
// cannot be used by approach A.
EditResult TextEditor::setMode(EditorMode newMode) {
    if (newMode == mode) {
        return {true, "Already using the " + getModeName() + " approach; history unchanged."};
    }
    mode = newMode;
    undoSnapshots.clear();
    redoSnapshots.clear();
    undoOps.clear();
    redoOps.clear();
    return {true, "Switched to the " + getModeName() +
                  " approach. The document was kept, but undo and redo history was cleared."};
}

void TextEditor::resetWithText(const string &text) {
    document = text;
    undoSnapshots.clear();
    redoSnapshots.clear();
    undoOps.clear();
    redoOps.clear();
}

// ================================================================
//  Read-only information
// ================================================================
EditorMode TextEditor::getMode() const { return mode; }

string TextEditor::getModeName() const {
    if (mode == SNAPSHOT_MODE) {
        return "snapshot-based";
    }
    return "inverse-operation-based";
}

string TextEditor::getDocument() const { return document; }
int TextEditor::getLength() const { return (int)document.size(); }

int TextEditor::getUndoCount() const {
    if (mode == SNAPSHOT_MODE) {
        return undoSnapshots.size();
    }
    return undoOps.size();
}

int TextEditor::getRedoCount() const {
    if (mode == SNAPSHOT_MODE) {
        return redoSnapshots.size();
    }
    return redoOps.size();
}

// Build the list of history lines, TOP of the stack first.
vector<string> TextEditor::getUndoDescriptions() const {
    vector<string> lines;
    if (mode == SNAPSHOT_MODE) {
        for (int i = undoSnapshots.size() - 1; i >= 0; i--) {
            string snap = undoSnapshots.getAt(i);
            lines.push_back("Snapshot of " + to_string(snap.size()) + " chars: \"" +
                            shortText(snap) + "\"");
        }
    } else {
        for (int i = undoOps.size() - 1; i >= 0; i--) {
            lines.push_back(describeOperation(undoOps.getAt(i)));
        }
    }
    return lines;
}

vector<string> TextEditor::getRedoDescriptions() const {
    vector<string> lines;
    if (mode == SNAPSHOT_MODE) {
        for (int i = redoSnapshots.size() - 1; i >= 0; i--) {
            string snap = redoSnapshots.getAt(i);
            lines.push_back("Snapshot of " + to_string(snap.size()) + " chars: \"" +
                            shortText(snap) + "\"");
        }
    } else {
        for (int i = redoOps.size() - 1; i >= 0; i--) {
            lines.push_back(describeOperation(redoOps.getAt(i)));
        }
    }
    return lines;
}

// Memory estimate = (size of the entry object) + (characters it stores).
// This ignores allocator overhead, so it is an ESTIMATE, but it is
// computed from the real data that is stored.
long long TextEditor::getUndoMemoryBytes() const {
    long long total = 0;
    if (mode == SNAPSHOT_MODE) {
        for (int i = 0; i < undoSnapshots.size(); i++) {
            total += sizeof(string) + undoSnapshots.getAt(i).size();
        }
    } else {
        for (int i = 0; i < undoOps.size(); i++) {
            Operation op = undoOps.getAt(i);
            total += sizeof(Operation) + op.text.size() + op.newText.size();
        }
    }
    return total;
}

long long TextEditor::getRedoMemoryBytes() const {
    long long total = 0;
    if (mode == SNAPSHOT_MODE) {
        for (int i = 0; i < redoSnapshots.size(); i++) {
            total += sizeof(string) + redoSnapshots.getAt(i).size();
        }
    } else {
        for (int i = 0; i < redoOps.size(); i++) {
            Operation op = redoOps.getAt(i);
            total += sizeof(Operation) + op.text.size() + op.newText.size();
        }
    }
    return total;
}
