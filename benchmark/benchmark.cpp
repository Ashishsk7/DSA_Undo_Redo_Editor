// benchmark.cpp
// ---------------------------------------------------------------
// Measures the snapshot approach and the inverse-operation approach
// on the SAME edit sequences and writes results/results.csv.
//
// For every combination of (document size, number of edits):
//   1. Build a starting document of the chosen size.
//   2. Do E random edits (insert / delete / replace)      -> "edit_ms"
//   3. Undo all E edits                                   -> "undo_ms"
//   4. Redo all E edits                                   -> "redo_ms"
//   5. Measure the history size after step 2 (E items on the undo stack).
//   6. Check correctness: undoing everything must give the starting
//      document, redoing everything must give the edited document, and
//      both approaches must end with exactly the same text.
// Each combination is repeated REPEATS times and the MEDIAN time is saved.
//
// The random edits come from a small fixed-seed generator, so both
// approaches get exactly the same edits and results can be repeated.
//
// Memory = the estimate from TextEditor::getUndoMemoryBytes()
//        = size of every stored entry + characters stored in it.
// It is computed from the real stored data, but it is an estimate: it
// ignores allocator overhead and spare vector capacity.
// ---------------------------------------------------------------
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include "../src/editor.h"

using namespace std;

const int REPEATS = 5;

// ---- tiny fixed-seed random number generator ----
unsigned int randomState = 2024;
int randomNumber(int limit) {                 // 0 .. limit-1
    randomState = randomState * 1103515245u + 12345u;
    return (int)((randomState / 65536u) % (unsigned int)limit);
}

// Starting text of the wanted length: letters a..z repeated.
string makeDocument(int size) {
    string text(size, 'a');
    for (int i = 0; i < size; i++) {
        text[i] = (char)('a' + i % 26);
    }
    return text;
}

// The result of one run of one approach.
struct RunResult {
    double editMs;
    double undoMs;
    double redoMs;
    long long undoBytes;        // history size after all edits
    long long redoBytes;        // history size after undoing everything
    string afterEdits;          // document after the edits
    string afterUndoAll;        // document after undoing everything
    string afterRedoAll;        // document after redoing everything
};

double millisecondsSince(chrono::steady_clock::time_point start) {
    chrono::duration<double, milli> elapsed = chrono::steady_clock::now() - start;
    return elapsed.count();
}

RunResult runOnce(EditorMode mode, int docSize, int numEdits) {
    randomState = 2024;                       // same edits for both approaches
    TextEditor editor(mode);
    string start = makeDocument(docSize);
    editor.resetWithText(start);

    RunResult result;

    // ---- phase 1: edits ----
    chrono::steady_clock::time_point t0 = chrono::steady_clock::now();
    for (int i = 0; i < numEdits; i++) {
        int kind = randomNumber(10);          // 0-3 insert, 4-6 delete, 7-9 replace
        int length = editor.getLength();
        if (kind <= 3 || length < 8) {
            editor.insertText(randomNumber(length + 1), "xyzzy");
        } else if (kind <= 6) {
            int position = randomNumber(length - 5);
            editor.deleteText(position, 1 + randomNumber(5));
        } else {
            int position = randomNumber(length - 5);
            editor.replaceText(position, 1 + randomNumber(5), "QWERT");
        }
    }
    result.editMs = millisecondsSince(t0);
    result.afterEdits = editor.getDocument();
    result.undoBytes = editor.getUndoMemoryBytes();

    // ---- phase 2: undo everything ----
    t0 = chrono::steady_clock::now();
    for (int i = 0; i < numEdits; i++) {
        editor.undo();
    }
    result.undoMs = millisecondsSince(t0);
    result.afterUndoAll = editor.getDocument();
    result.redoBytes = editor.getRedoMemoryBytes();

    // ---- phase 3: redo everything ----
    t0 = chrono::steady_clock::now();
    for (int i = 0; i < numEdits; i++) {
        editor.redo();
    }
    result.redoMs = millisecondsSince(t0);
    result.afterRedoAll = editor.getDocument();
    return result;
}

double medianOf(vector<double> values) {
    sort(values.begin(), values.end());
    return values[values.size() / 2];
}

int main() {
    int docSizes[] = {100, 1000, 10000, 100000};
    int editCounts[] = {10, 100, 500};

    // list of (size, edits) combinations
    vector<pair<int, int> > cases;
    for (int a = 0; a < 4; a++) {
        for (int b = 0; b < 3; b++) {
            cases.push_back(make_pair(docSizes[a], editCounts[b]));
        }
    }
    cases.push_back(make_pair(1000000, 10));     // a very large document
    cases.push_back(make_pair(1000000, 100));

    ofstream csv("results/results.csv");
    if (!csv) {
        cerr << "ERROR: cannot write results/results.csv. Run from the project root (use ./benchmark.sh)." << endl;
        return 1;
    }
    csv << "mode,doc_size,num_edits,edit_ms,undo_ms,redo_ms,total_ms,undo_stack_bytes,redo_stack_bytes,correct\n";

    cout << "mode      doc_size  edits   edit_ms   undo_ms   redo_ms  total_ms  undo_stack_bytes  correct" << endl;

    int wrongCount = 0;
    for (int c = 0; c < (int)cases.size(); c++) {
        int docSize = cases[c].first;
        int numEdits = cases[c].second;

        vector<double> editTimes[2], undoTimes[2], redoTimes[2];
        RunResult last[2];

        for (int repeat = 0; repeat < REPEATS; repeat++) {
            for (int m = 0; m < 2; m++) {
                EditorMode mode = (m == 0) ? SNAPSHOT_MODE : INVERSE_MODE;
                RunResult r = runOnce(mode, docSize, numEdits);
                editTimes[m].push_back(r.editMs);
                undoTimes[m].push_back(r.undoMs);
                redoTimes[m].push_back(r.redoMs);
                last[m] = r;
            }
        }

        // correctness for each approach
        string startText = makeDocument(docSize);
        bool snapshotCorrect = (last[0].afterUndoAll == startText) &&
                               (last[0].afterRedoAll == last[0].afterEdits);
        bool inverseCorrect = (last[1].afterUndoAll == startText) &&
                              (last[1].afterRedoAll == last[1].afterEdits);
        bool sameText = (last[0].afterEdits == last[1].afterEdits);

        for (int m = 0; m < 2; m++) {
            bool correct = (m == 0 ? snapshotCorrect : inverseCorrect) && sameText;
            if (!correct) wrongCount++;
            double e = medianOf(editTimes[m]);
            double u = medianOf(undoTimes[m]);
            double r = medianOf(redoTimes[m]);
            string name = (m == 0) ? "snapshot" : "inverse";

            csv << name << "," << docSize << "," << numEdits << "," << e << "," << u << "," << r
                << "," << (e + u + r) << "," << last[m].undoBytes << "," << last[m].redoBytes
                << "," << (correct ? "yes" : "NO") << "\n";

            cout << name << string(10 - name.size(), ' ')
                 << docSize << string(10 - to_string(docSize).size(), ' ')
                 << numEdits << string(8 - to_string(numEdits).size(), ' ')
                 << e << "  " << u << "  " << r << "  " << (e + u + r) << "  "
                 << last[m].undoBytes << "  " << (correct ? "yes" : "NO") << endl;
        }
    }

    cout << "\nSaved results/results.csv" << endl;
    if (wrongCount > 0) {
        cout << "WARNING: " << wrongCount << " run(s) were NOT correct!" << endl;
        return 1;
    }
    cout << "Correctness: every run restored the starting text after undo-all, the edited text after redo-all,"
         << " and both approaches ended with identical text." << endl;
    return 0;
}
