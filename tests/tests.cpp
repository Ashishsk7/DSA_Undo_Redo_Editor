// tests.cpp
// ---------------------------------------------------------------
// Automated tests for the Stack class and for BOTH undo/redo approaches.
//
// How it works (simple):
//   * Every test is a small function that does some editor actions and
//     then calls expectText / expectNumber / expectBool.
//   * "Mode tests" are run TWICE: once with the snapshot approach and
//     once with the inverse-operation approach. Both must give the
//     same expected result.
//   * Every check prints PASS or FAIL with the EXPECTED and ACTUAL
//     value, and is also saved in results/test_results.csv.
//   * The program returns 1 (failure) if any check failed.
//
// Compile and run from the project root with:  ./test.sh
// ---------------------------------------------------------------
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "../src/editor.h"

using namespace std;

// ---------------------------------------------------------------
//  Tiny test framework
// ---------------------------------------------------------------
struct CheckRow {
    string testId;
    string testName;
    string mode;
    string check;
    string expected;
    string actual;
    bool pass;
};

vector<CheckRow> allRows;        // every check that was run
string currentId = "";
string currentName = "";
string currentMode = "";
int failedChecks = 0;
int totalChecks = 0;

void record(const string &what, const string &expected, const string &actual) {
    bool pass = (expected == actual);
    totalChecks++;
    if (!pass) {
        failedChecks++;
    }
    allRows.push_back({currentId, currentName, currentMode, what, expected, actual, pass});
    cout << "  [" << (pass ? "PASS" : "FAIL") << "] " << what
         << " | expected: \"" << expected << "\" | actual: \"" << actual << "\"" << endl;
}

void expectText(const string &what, const string &expected, const string &actual) {
    record(what, expected, actual);
}
void expectNumber(const string &what, long long expected, long long actual) {
    record(what, to_string(expected), to_string(actual));
}
void expectBool(const string &what, bool expected, bool actual) {
    record(what, expected ? "true" : "false", actual ? "true" : "false");
}

string modeName(EditorMode mode) {
    return mode == SNAPSHOT_MODE ? "snapshot" : "inverse";
}

int testsRun = 0;
int testsPassed = 0;

// Run one test with an editor in BOTH modes.
void runModeTest(const string &id, const string &name, void (*testFunction)(TextEditor &)) {
    EditorMode modes[2] = {SNAPSHOT_MODE, INVERSE_MODE};
    for (int i = 0; i < 2; i++) {
        currentId = id;
        currentName = name;
        currentMode = modeName(modes[i]);
        cout << "\n== " << id << " " << name << " [" << currentMode << "]" << endl;
        int failedBefore = failedChecks;
        TextEditor editor(modes[i]);
        testFunction(editor);
        testsRun++;
        if (failedChecks == failedBefore) {
            testsPassed++;
        }
    }
}

// Run one test that does not depend on a mode.
void runPlainTest(const string &id, const string &name, void (*testFunction)()) {
    currentId = id;
    currentName = name;
    currentMode = "both/none";
    cout << "\n== " << id << " " << name << endl;
    int failedBefore = failedChecks;
    testFunction();
    testsRun++;
    if (failedChecks == failedBefore) {
        testsPassed++;
    }
}

// ---------------------------------------------------------------
//  Tests that use the editor (run in both modes)
// ---------------------------------------------------------------
void t01_insertIntoEmpty(TextEditor &ed) {
    EditResult r = ed.insertText(0, "Hello");
    expectBool("insert accepted", true, r.ok);
    expectText("document", "Hello", ed.getDocument());
    expectNumber("undo stack size", 1, ed.getUndoCount());
}

void t02_insertAtBeginning(TextEditor &ed) {
    ed.resetWithText("World");
    ed.insertText(0, "Hello ");
    expectText("document", "Hello World", ed.getDocument());
}

void t03_insertAtEnd(TextEditor &ed) {
    ed.resetWithText("Hello");
    ed.insertText(5, " World");
    expectText("document", "Hello World", ed.getDocument());
}

void t04_insertInMiddle(TextEditor &ed) {
    ed.resetWithText("Hello");
    ed.insertText(2, "XY");
    expectText("document", "HeXYllo", ed.getDocument());
}

void t05_deleteText(TextEditor &ed) {
    ed.resetWithText("Hello World");
    EditResult r = ed.deleteText(5, 6);
    expectBool("delete accepted", true, r.ok);
    expectText("document", "Hello", ed.getDocument());
}

void t06_replaceText(TextEditor &ed) {
    ed.resetWithText("Hello World");
    EditResult r = ed.replaceText(6, 5, "There");
    expectBool("replace accepted", true, r.ok);
    expectText("document", "Hello There", ed.getDocument());
}

void t07_undoInsertion(TextEditor &ed) {
    ed.insertText(0, "Hello");
    EditResult r = ed.undo();
    expectBool("undo accepted", true, r.ok);
    expectText("document after undo", "", ed.getDocument());
    expectNumber("undo stack size", 0, ed.getUndoCount());
    expectNumber("redo stack size", 1, ed.getRedoCount());
}

void t08_undoDeletion(TextEditor &ed) {
    ed.resetWithText("Hello World");
    ed.deleteText(5, 6);
    ed.undo();
    expectText("document after undo", "Hello World", ed.getDocument());
}

void t09_undoReplacement(TextEditor &ed) {
    ed.resetWithText("Hello World");
    ed.replaceText(6, 5, "There");
    ed.undo();
    expectText("document after undo", "Hello World", ed.getDocument());
}

void t10_redoInsertion(TextEditor &ed) {
    ed.insertText(0, "Hello");
    ed.undo();
    EditResult r = ed.redo();
    expectBool("redo accepted", true, r.ok);
    expectText("document after redo", "Hello", ed.getDocument());
    expectNumber("undo stack size", 1, ed.getUndoCount());
    expectNumber("redo stack size", 0, ed.getRedoCount());
}

void t11_redoDeletion(TextEditor &ed) {
    ed.resetWithText("Hello World");
    ed.deleteText(5, 6);
    ed.undo();
    ed.redo();
    expectText("document after redo", "Hello", ed.getDocument());
}

void t12_redoReplacement(TextEditor &ed) {
    ed.resetWithText("Hello World");
    ed.replaceText(6, 5, "There");
    ed.undo();
    ed.redo();
    expectText("document after redo", "Hello There", ed.getDocument());
}

void t13_undoOnEmptyStack(TextEditor &ed) {
    EditResult r = ed.undo();
    expectBool("undo rejected on fresh editor", false, r.ok);
    expectText("document unchanged", "", ed.getDocument());
    // also after every edit has been undone
    ed.insertText(0, "A");
    ed.undo();
    EditResult r2 = ed.undo();
    expectBool("undo rejected after undoing everything", false, r2.ok);
    expectNumber("redo stack still has 1 item", 1, ed.getRedoCount());
}

void t14_redoOnEmptyStack(TextEditor &ed) {
    EditResult r = ed.redo();
    expectBool("redo rejected on fresh editor", false, r.ok);
    ed.insertText(0, "A");
    EditResult r2 = ed.redo();
    expectBool("redo rejected when nothing was undone", false, r2.ok);
    expectText("document unchanged", "A", ed.getDocument());
}

void t15_newEditClearsRedo(TextEditor &ed) {
    ed.insertText(0, "A");
    ed.insertText(1, "B");
    ed.undo();
    expectText("document after undo", "A", ed.getDocument());
    expectNumber("redo stack size before new edit", 1, ed.getRedoCount());
    ed.insertText(1, "C");
    expectText("document after new edit", "AC", ed.getDocument());
    expectNumber("redo stack size after new edit", 0, ed.getRedoCount());
    EditResult r = ed.redo();
    expectBool("redo rejected after new edit", false, r.ok);
    expectText("document unchanged by failed redo", "AC", ed.getDocument());
}

void t16_invalidPositions(TextEditor &ed) {
    ed.resetWithText("Hello");
    expectBool("insert at -1 rejected", false, ed.insertText(-1, "x").ok);
    expectBool("insert at 6 rejected (length is 5)", false, ed.insertText(6, "x").ok);
    expectBool("delete at 5 rejected (last index is 4)", false, ed.deleteText(5, 1).ok);
    expectBool("delete at -1 rejected", false, ed.deleteText(-1, 1).ok);
    expectBool("replace at 5 rejected", false, ed.replaceText(5, 1, "x").ok);
    expectBool("replace at -2 rejected", false, ed.replaceText(-2, 1, "x").ok);
    expectText("document unchanged", "Hello", ed.getDocument());
    expectNumber("undo stack still empty (invalid edits not stored)", 0, ed.getUndoCount());
}

void t17_emptyText(TextEditor &ed) {
    ed.resetWithText("Hello");
    expectBool("insert of empty text rejected", false, ed.insertText(0, "").ok);
    expectBool("replace with empty text rejected", false, ed.replaceText(0, 2, "").ok);
    expectText("document unchanged", "Hello", ed.getDocument());
    expectNumber("undo stack size", 0, ed.getUndoCount());
}

void t18_zeroAndBadLengths(TextEditor &ed) {
    ed.resetWithText("Hello");
    expectBool("delete of length 0 rejected", false, ed.deleteText(2, 0).ok);
    expectBool("delete of length -3 rejected", false, ed.deleteText(2, -3).ok);
    expectBool("delete beyond the end rejected", false, ed.deleteText(3, 10).ok);
    expectBool("replace of length 0 rejected", false, ed.replaceText(0, 0, "x").ok);
    expectBool("replace beyond the end rejected", false, ed.replaceText(4, 2, "x").ok);
    expectText("document unchanged", "Hello", ed.getDocument());
    expectNumber("undo stack size", 0, ed.getUndoCount());
}

void t19_boundaryPositions(TextEditor &ed) {
    ed.resetWithText("abc");
    ed.insertText(0, "X");                       // Xabc
    expectText("insert at position 0", "Xabc", ed.getDocument());
    ed.insertText(4, "Y");                       // XabcY (position == length)
    expectText("insert at position == length", "XabcY", ed.getDocument());
    ed.deleteText(0, 1);                         // abcY
    expectText("delete first character", "abcY", ed.getDocument());
    ed.deleteText(3, 1);                         // abc
    expectText("delete last character", "abc", ed.getDocument());
    ed.replaceText(2, 1, "Z");                   // abZ
    expectText("replace last character", "abZ", ed.getDocument());
    ed.deleteText(0, 3);                         // (empty)
    expectText("delete the whole document", "", ed.getDocument());
    for (int i = 0; i < 6; i++) {
        ed.undo();
    }
    expectText("six undos restore the starting text", "abc", ed.getDocument());
}

void t20_multipleUndos(TextEditor &ed) {
    ed.insertText(0, "a");
    ed.insertText(1, "b");
    ed.insertText(2, "c");
    ed.insertText(3, "d");
    ed.insertText(4, "e");
    expectText("after five inserts", "abcde", ed.getDocument());
    ed.undo();
    ed.undo();
    ed.undo();
    expectText("after three undos", "ab", ed.getDocument());
    expectNumber("undo stack size", 2, ed.getUndoCount());
    expectNumber("redo stack size", 3, ed.getRedoCount());
}

void t21_multipleRedos(TextEditor &ed) {
    ed.insertText(0, "a");
    ed.insertText(1, "b");
    ed.insertText(2, "c");
    ed.insertText(3, "d");
    ed.insertText(4, "e");
    for (int i = 0; i < 5; i++) {
        ed.undo();
    }
    expectText("after five undos", "", ed.getDocument());
    ed.redo();
    ed.redo();
    ed.redo();
    expectText("after three redos", "abc", ed.getDocument());
    expectNumber("undo stack size", 3, ed.getUndoCount());
    expectNumber("redo stack size", 2, ed.getRedoCount());
}

void t22_assignmentSequence(TextEditor &ed) {
    // edit - edit - undo - redo - new edit (sequence from the assignment hint)
    ed.insertText(0, "Hello");
    ed.insertText(5, " World");
    expectText("two edits", "Hello World", ed.getDocument());
    ed.undo();
    expectText("undo", "Hello", ed.getDocument());
    ed.redo();
    expectText("redo", "Hello World", ed.getDocument());
    ed.undo();
    ed.insertText(5, "!");
    expectText("new edit after undo", "Hello!", ed.getDocument());
    expectBool("redo is now impossible", false, ed.redo().ok);
    ed.undo();
    expectText("undo the new edit", "Hello", ed.getDocument());
    ed.undo();
    expectText("undo the first edit", "", ed.getDocument());
    expectBool("one more undo is rejected", false, ed.undo().ok);
}

void t23_switchingImplementation(TextEditor &ed) {
    EditorMode first = ed.getMode();
    EditorMode second = (first == SNAPSHOT_MODE) ? INVERSE_MODE : SNAPSHOT_MODE;
    ed.insertText(0, "Hello");
    ed.insertText(5, "!");
    ed.undo();
    expectNumber("undo count before switch", 1, ed.getUndoCount());
    expectNumber("redo count before switch", 1, ed.getRedoCount());

    EditResult same = ed.setMode(first);       // switching to the same mode
    expectBool("switch to same mode accepted", true, same.ok);
    expectNumber("same-mode switch keeps history", 1, ed.getUndoCount());

    ed.setMode(second);                        // real switch
    expectText("document kept after switch", "Hello", ed.getDocument());
    expectNumber("undo stack cleared by switch", 0, ed.getUndoCount());
    expectNumber("redo stack cleared by switch", 0, ed.getRedoCount());
    expectBool("undo rejected right after switch", false, ed.undo().ok);

    ed.insertText(5, " there");               // works in the new mode
    expectText("edit in new mode", "Hello there", ed.getDocument());
    ed.undo();
    expectText("undo in new mode", "Hello", ed.getDocument());

    ed.setMode(first);                         // switch back
    expectText("document kept after switching back", "Hello", ed.getDocument());
    expectNumber("history cleared again", 0, ed.getUndoCount() + ed.getRedoCount());
}

void t24_emptyDocument(TextEditor &ed) {
    expectBool("delete on empty document rejected", false, ed.deleteText(0, 1).ok);
    expectBool("replace on empty document rejected", false, ed.replaceText(0, 1, "x").ok);
    expectBool("clear on empty document rejected", false, ed.clearDocument().ok);
    expectNumber("undo stack size", 0, ed.getUndoCount());
    expectText("document", "", ed.getDocument());
}

void t25_invalidEditKeepsRedo(TextEditor &ed) {
    ed.insertText(0, "A");
    ed.undo();
    expectBool("invalid insert rejected", false, ed.insertText(5, "x").ok);
    expectNumber("redo stack NOT cleared by an invalid edit", 1, ed.getRedoCount());
    ed.redo();
    expectText("redo still works", "A", ed.getDocument());
}

void t26_clearDocumentUndo(TextEditor &ed) {
    ed.resetWithText("Hello");
    expectBool("clear accepted", true, ed.clearDocument().ok);
    expectText("document after clear", "", ed.getDocument());
    ed.undo();
    expectText("undo restores the cleared text", "Hello", ed.getDocument());
    ed.redo();
    expectText("redo clears again", "", ed.getDocument());
}

void t27_newlinesAndSymbols(TextEditor &ed) {
    ed.insertText(0, "line1\nline2");
    expectNumber("length counts the new line as 1 character", 11, ed.getLength());
    ed.replaceText(5, 1, " & ");
    expectText("replace the new line", "line1 & line2", ed.getDocument());
    ed.undo();
    expectText("undo", "line1\nline2", ed.getDocument());
}

void t28_historyTopInfo(TextEditor &ed) {
    ed.insertText(0, "Hi");
    ed.insertText(2, "!");
    vector<string> lines = ed.getUndoDescriptions();
    expectNumber("history lines", 2, lines.size());
    if (ed.getMode() == SNAPSHOT_MODE) {
        expectText("top of undo stack (snapshot taken before the last edit)",
                   "Snapshot of 2 chars: \"Hi\"", lines[0]);
    } else {
        expectText("top of undo stack (inverse of the last edit)",
                   "DELETE at 2: \"!\"", lines[0]);
    }
    ed.undo();
    vector<string> redoLines = ed.getRedoDescriptions();
    expectNumber("redo history lines", 1, redoLines.size());
    if (ed.getMode() == SNAPSHOT_MODE) {
        expectText("top of redo stack", "Snapshot of 3 chars: \"Hi!\"", redoLines[0]);
    } else {
        expectText("top of redo stack", "INSERT at 2: \"!\"", redoLines[0]);
    }
}

// ---------------------------------------------------------------
//  Tests that do not belong to one mode
// ---------------------------------------------------------------
void t29_stackClass() {
    Stack<int> s;
    expectBool("new stack is empty", true, s.isEmpty());
    expectNumber("pop on empty stack returns default 0", 0, s.pop());
    s.push(10);
    s.push(20);
    s.push(30);
    expectNumber("size after 3 pushes", 3, s.size());
    expectNumber("peek shows the top (30)", 30, s.peek());
    expectNumber("peek does not remove", 3, s.size());
    expectNumber("first pop is 30 (LIFO)", 30, s.pop());
    expectNumber("second pop is 20 (LIFO)", 20, s.pop());
    expectNumber("third pop is 10 (LIFO)", 10, s.pop());
    expectBool("empty after popping everything", true, s.isEmpty());
    s.push(1);
    s.push(2);
    s.clear();
    expectNumber("size after clear", 0, s.size());
    expectBool("empty after clear", true, s.isEmpty());
}

void t30_memoryEstimate() {
    // 10000 characters, then 5 small inserts.
    string big(10000, 'a');
    TextEditor snap(SNAPSHOT_MODE);
    TextEditor inv(INVERSE_MODE);
    snap.resetWithText(big);
    inv.resetWithText(big);
    for (int i = 0; i < 5; i++) {
        snap.insertText(0, "x");
        inv.insertText(0, "x");
    }
    long long snapBytes = snap.getUndoMemoryBytes();
    long long invBytes = inv.getUndoMemoryBytes();
    expectBool("snapshot history stores at least 5 full copies (>= 50000 bytes)", true, snapBytes >= 50000);
    expectBool("inverse history is tiny (< 1000 bytes)", true, invBytes < 1000);
    expectBool("snapshot history is larger than inverse history", true, snapBytes > invBytes);
    expectText("both documents are identical", snap.getDocument(), inv.getDocument());
}

// A fixed script run on both modes; the result is compared with a hand-checked text.
void applyScript(TextEditor &ed) {
    ed.insertText(0, "The quick fox");      // The quick fox
    ed.insertText(9, " brown");             // The quick brown fox
    ed.replaceText(4, 5, "slow");           // The slow brown fox
    ed.deleteText(8, 6);                    // The slow fox
    ed.undo();                              // The slow brown fox
    ed.undo();                              // The quick brown fox
    ed.redo();                              // The slow brown fox
    ed.insertText(18, " jumps");            // The slow brown fox jumps
    ed.deleteText(0, 4);                    // slow brown fox jumps
    ed.undo();                              // The slow brown fox jumps
    ed.undo();                              // The slow brown fox
    ed.undo();                              // The quick brown fox
    ed.redo();                              // The slow brown fox
}

void t31_scriptedEquivalence() {
    TextEditor snap(SNAPSHOT_MODE);
    TextEditor inv(INVERSE_MODE);
    applyScript(snap);
    applyScript(inv);
    expectText("snapshot final document", "The slow brown fox", snap.getDocument());
    expectText("inverse final document", "The slow brown fox", inv.getDocument());
    expectText("both approaches give the same document", snap.getDocument(), inv.getDocument());
    expectNumber("snapshot undo stack size (E1, E2, E3 remain)", 3, snap.getUndoCount());
    expectNumber("inverse undo stack size (E1, E2, E3 remain)", 3, inv.getUndoCount());
    expectNumber("snapshot redo stack size (E6, E5 waiting)", 2, snap.getRedoCount());
    expectNumber("inverse redo stack size (E6, E5 waiting)", 2, inv.getRedoCount());
}

// ---------------------------------------------------------------
//  Randomised test with an independent "oracle".
//  The oracle is a third, very simple model: a list of every document
//  state and a pointer to the current one. Undo/redo just move the
//  pointer; a new edit cuts off the future. It has its own validity
//  rules, so it does not share code with the editor.
// ---------------------------------------------------------------
unsigned int randomState = 12345;
int randomNumber(int limit) {                 // number from 0 to limit-1
    randomState = randomState * 1103515245u + 12345u;
    return (int)((randomState / 65536u) % (unsigned int)limit);
}

void t32_randomisedAgainstOracle() {
    TextEditor snap(SNAPSHOT_MODE);
    TextEditor inv(INVERSE_MODE);
    vector<string> states;
    states.push_back("");
    int current = 0;

    int mismatches = 0;
    int steps = 4000;
    int acceptedEdits = 0, acceptedUndos = 0, acceptedRedos = 0, rejected = 0;
    for (int step = 0; step < steps; step++) {
        string doc = states[current];
        int len = (int)doc.size();
        int action = randomNumber(6);
        bool snapOk = false, invOk = false, oracleOk = false;

        if (action == 0 || action == 1) {                       // insert (a bit more often)
            int pos = randomNumber(len + 4) - 1;                // -1 .. len+2 (some invalid)
            string text = randomNumber(8) == 0 ? "" : string(1 + randomNumber(4), (char)('a' + randomNumber(26)));
            snapOk = snap.insertText(pos, text).ok;
            invOk = inv.insertText(pos, text).ok;
            oracleOk = (!text.empty() && pos >= 0 && pos <= len);
            if (oracleOk) {
                string next = doc;
                next.insert(pos, text);
                states.resize(current + 1);
                states.push_back(next);
                current++;
                acceptedEdits++;
            }
        } else if (action == 2) {                               // delete
            int pos = randomNumber(len + 3) - 1;
            int count = randomNumber(6) - 1;                    // -1 .. 4 (some invalid)
            snapOk = snap.deleteText(pos, count).ok;
            invOk = inv.deleteText(pos, count).ok;
            oracleOk = (len > 0 && count >= 1 && pos >= 0 && pos < len && pos + count <= len);
            if (oracleOk) {
                string next = doc;
                next.erase(pos, count);
                states.resize(current + 1);
                states.push_back(next);
                current++;
                acceptedEdits++;
            }
        } else if (action == 3) {                               // replace
            int pos = randomNumber(len + 3) - 1;
            int count = randomNumber(6) - 1;
            string text = randomNumber(8) == 0 ? "" : string(1 + randomNumber(4), (char)('A' + randomNumber(26)));
            snapOk = snap.replaceText(pos, count, text).ok;
            invOk = inv.replaceText(pos, count, text).ok;
            oracleOk = (len > 0 && count >= 1 && pos >= 0 && pos < len && pos + count <= len && !text.empty());
            if (oracleOk) {
                string next = doc;
                next.replace(pos, count, text);
                states.resize(current + 1);
                states.push_back(next);
                current++;
                acceptedEdits++;
            }
        } else if (action == 4) {                               // undo
            snapOk = snap.undo().ok;
            invOk = inv.undo().ok;
            oracleOk = (current > 0);
            if (oracleOk) {
                current--;
                acceptedUndos++;
            }
        } else {                                                // redo
            snapOk = snap.redo().ok;
            invOk = inv.redo().ok;
            oracleOk = (current + 1 < (int)states.size());
            if (oracleOk) {
                current++;
                acceptedRedos++;
            }
        }
        if (!oracleOk) {
            rejected++;
        }

        // compare everything after every single step
        if (snapOk != oracleOk || invOk != oracleOk ||
            snap.getDocument() != states[current] || inv.getDocument() != states[current] ||
            snap.getUndoCount() != current || inv.getUndoCount() != current ||
            snap.getRedoCount() != (int)states.size() - 1 - current ||
            inv.getRedoCount() != (int)states.size() - 1 - current) {
            mismatches++;
        }
    }
    string mix = to_string(steps) + " steps: " + to_string(acceptedEdits) + " edits, " +
                 to_string(acceptedUndos) + " undos, " + to_string(acceptedRedos) +
                 " redos, " + to_string(rejected) + " rejected";
    expectBool("the random run really mixed all kinds of actions (" + mix + ")", true,
               acceptedEdits > 100 && acceptedUndos > 100 && acceptedRedos > 100 && rejected > 100);
    expectNumber("steps where snapshot / inverse / oracle disagreed", 0, mismatches);
    expectBool("final documents of both approaches are identical (length " +
               to_string(snap.getLength()) + ")", true, snap.getDocument() == inv.getDocument());
}

// ---------------------------------------------------------------
//  Save all checks to results/test_results.csv
// ---------------------------------------------------------------
string csvField(const string &text) {
    string clean = "";
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == '\n') {
            clean += "\\n";
        } else if (text[i] == '"') {
            clean += "\"\"";
        } else {
            clean += text[i];
        }
    }
    return "\"" + clean + "\"";
}

void saveCsv(const string &path) {
    ofstream file(path);
    if (!file) {
        cout << "\n(Note: could not write " << path << ". Run the tests from the project root.)" << endl;
        return;
    }
    file << "test_id,test_name,mode,check,expected,actual,result\n";
    for (int i = 0; i < (int)allRows.size(); i++) {
        const CheckRow &row = allRows[i];
        file << row.testId << "," << csvField(row.testName) << "," << row.mode << ","
             << csvField(row.check) << "," << csvField(row.expected) << ","
             << csvField(row.actual) << "," << (row.pass ? "PASS" : "FAIL") << "\n";
    }
    cout << "\nSaved every check to " << path << endl;
}

int main() {
    cout << "=== Automated tests: Stack + Undo/Redo (snapshot and inverse) ===" << endl;

    runModeTest("T01", "Insert into an empty document", t01_insertIntoEmpty);
    runModeTest("T02", "Insert at the beginning", t02_insertAtBeginning);
    runModeTest("T03", "Insert at the end", t03_insertAtEnd);
    runModeTest("T04", "Insert in the middle", t04_insertInMiddle);
    runModeTest("T05", "Delete text", t05_deleteText);
    runModeTest("T06", "Replace text", t06_replaceText);
    runModeTest("T07", "Undo an insertion", t07_undoInsertion);
    runModeTest("T08", "Undo a deletion", t08_undoDeletion);
    runModeTest("T09", "Undo a replacement", t09_undoReplacement);
    runModeTest("T10", "Redo an insertion", t10_redoInsertion);
    runModeTest("T11", "Redo a deletion", t11_redoDeletion);
    runModeTest("T12", "Redo a replacement", t12_redoReplacement);
    runModeTest("T13", "Undo on an empty stack", t13_undoOnEmptyStack);
    runModeTest("T14", "Redo on an empty stack", t14_redoOnEmptyStack);
    runModeTest("T15", "New edit after undo clears redo history", t15_newEditClearsRedo);
    runModeTest("T16", "Invalid positions are rejected", t16_invalidPositions);
    runModeTest("T17", "Empty text is rejected", t17_emptyText);
    runModeTest("T18", "Zero-length and too-long deletions are rejected", t18_zeroAndBadLengths);
    runModeTest("T19", "Boundary positions (first, last, whole document)", t19_boundaryPositions);
    runModeTest("T20", "Multiple consecutive undos", t20_multipleUndos);
    runModeTest("T21", "Multiple consecutive redos", t21_multipleRedos);
    runModeTest("T22", "edit-edit-undo-redo-new edit sequence", t22_assignmentSequence);
    runModeTest("T23", "Switching implementation keeps text, clears history", t23_switchingImplementation);
    runModeTest("T24", "Edits on an empty document are rejected", t24_emptyDocument);
    runModeTest("T25", "Invalid edit does not clear redo history", t25_invalidEditKeepsRedo);
    runModeTest("T26", "Clear document can be undone and redone", t26_clearDocumentUndo);
    runModeTest("T27", "New lines and symbols", t27_newlinesAndSymbols);
    runModeTest("T28", "History shows the top of each stack", t28_historyTopInfo);
    runPlainTest("T29", "Custom Stack class (LIFO, peek, clear, empty)", t29_stackClass);
    runPlainTest("T30", "Memory estimate: snapshot vs inverse", t30_memoryEstimate);
    runPlainTest("T31", "Same script on both approaches gives the same text", t31_scriptedEquivalence);
    runPlainTest("T32", "4000 random actions compared with an independent oracle", t32_randomisedAgainstOracle);

    cout << "\n==============================================" << endl;
    cout << "Test runs : " << testsRun << "  (T01-T28 run twice: once per approach)" << endl;
    cout << "Passed    : " << testsPassed << endl;
    cout << "Failed    : " << (testsRun - testsPassed) << endl;
    cout << "Checks    : " << totalChecks << " total, " << failedChecks << " failed" << endl;

    saveCsv("results/test_results.csv");

    if (failedChecks > 0) {
        cout << "RESULT: SOME TESTS FAILED" << endl;
        return 1;
    }
    cout << "RESULT: ALL TESTS PASSED" << endl;
    return 0;
}
