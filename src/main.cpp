// main.cpp
// ---------------------------------------------------------------
// A simple console (text menu) program for the undo/redo editor.
// It only talks to the user. All the real work is done by TextEditor
// (editor.cpp), so this file contains no undo/redo logic.
//
// Compile from the project root:
//   g++ -std=c++17 -Wall -Wextra -o build/console src/main.cpp src/editor.cpp
// ---------------------------------------------------------------
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "editor.h"

using namespace std;

// Ask for a whole number. Returns false if the user typed something else.
bool readNumber(const string &question, int &number) {
    cout << question;
    string line;
    getline(cin, line);
    istringstream reader(line);
    reader >> number;
    if (reader.fail()) {
        return false;
    }
    string leftover;
    reader >> leftover;            // anything after the number?
    return leftover.empty();
}

// Ask for a line of text. "\n" typed by the user becomes a new line.
string readText(const string &question) {
    cout << question;
    string line;
    getline(cin, line);
    string text = "";
    for (int i = 0; i < (int)line.size(); i++) {
        if (line[i] == '\\' && i + 1 < (int)line.size() && line[i + 1] == 'n') {
            text += '\n';
            i++;
        } else {
            text += line[i];
        }
    }
    return text;
}

void showResult(const EditResult &result) {
    if (result.ok) {
        cout << "  [OK]    " << result.message << endl;
    } else {
        cout << "  [ERROR] " << result.message << endl;
    }
}

void showState(const TextEditor &editor) {
    cout << "\n--------------------------------------------\n";
    cout << "Approach : " << editor.getModeName() << endl;
    cout << "Document : \"" << editor.getDocument() << "\"  ("
         << editor.getLength() << " characters)" << endl;

    vector<string> undoLines = editor.getUndoDescriptions();
    vector<string> redoLines = editor.getRedoDescriptions();

    cout << "Undo stack (" << undoLines.size() << " items, top first):" << endl;
    for (int i = 0; i < (int)undoLines.size(); i++) {
        cout << "   " << (i == 0 ? "TOP -> " : "       ") << undoLines[i] << endl;
    }
    cout << "Redo stack (" << redoLines.size() << " items, top first):" << endl;
    for (int i = 0; i < (int)redoLines.size(); i++) {
        cout << "   " << (i == 0 ? "TOP -> " : "       ") << redoLines[i] << endl;
    }
    cout << "History memory estimate: undo " << editor.getUndoMemoryBytes()
         << " bytes, redo " << editor.getRedoMemoryBytes() << " bytes" << endl;
    cout << "--------------------------------------------\n";
}

void showMenu() {
    cout << "\n1. Insert text      2. Delete text     3. Replace text\n";
    cout << "4. Undo             5. Redo            6. Clear document\n";
    cout << "7. Switch approach  8. Show state      0. Quit\n";
}

int main() {
    TextEditor editor(SNAPSHOT_MODE);
    cout << "=== Undo History for a Text Editor (stacks) ===\n";
    cout << "Positions start at 0. Type \\n inside text for a new line.\n";
    showState(editor);

    bool running = true;
    while (running) {
        showMenu();
        int choice = -1;
        if (!readNumber("Choose: ", choice)) {
            if (cin.eof()) {
                break;            // input finished (for example Ctrl+D)
            }
            cout << "  [ERROR] Please type a number from the menu.\n";
            continue;
        }

        if (choice == 1) {
            int position;
            if (!readNumber("Position: ", position)) {
                cout << "  [ERROR] Position must be a whole number.\n";
                continue;
            }
            string text = readText("Text to insert: ");
            showResult(editor.insertText(position, text));
        } else if (choice == 2) {
            int position, length;
            if (!readNumber("Position: ", position) || !readNumber("How many characters: ", length)) {
                cout << "  [ERROR] Position and length must be whole numbers.\n";
                continue;
            }
            showResult(editor.deleteText(position, length));
        } else if (choice == 3) {
            int position, length;
            if (!readNumber("Position: ", position) || !readNumber("How many characters to replace: ", length)) {
                cout << "  [ERROR] Position and length must be whole numbers.\n";
                continue;
            }
            string text = readText("New text: ");
            showResult(editor.replaceText(position, length, text));
        } else if (choice == 4) {
            showResult(editor.undo());
        } else if (choice == 5) {
            showResult(editor.redo());
        } else if (choice == 6) {
            showResult(editor.clearDocument());
        } else if (choice == 7) {
            if (editor.getMode() == SNAPSHOT_MODE) {
                showResult(editor.setMode(INVERSE_MODE));
            } else {
                showResult(editor.setMode(SNAPSHOT_MODE));
            }
        } else if (choice == 8) {
            // state is printed below
        } else if (choice == 0) {
            running = false;
            continue;
        } else {
            cout << "  [ERROR] Unknown menu number.\n";
            continue;
        }
        showState(editor);
    }
    cout << "Goodbye.\n";
    return 0;
}
