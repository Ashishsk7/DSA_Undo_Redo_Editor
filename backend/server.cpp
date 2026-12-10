// server.cpp
// ---------------------------------------------------------------
// A tiny local web server written in C++ (no third-party library).
//
// Its job:
//   1. Serve the web page files (frontend/, results/, assets/).
//   2. Answer "/api/..." requests by calling the REAL TextEditor
//      class from src/editor.cpp. All undo/redo work happens there;
//      this file only translates between HTTP and TextEditor.
//
// The web page (JavaScript) never edits text or manages history by
// itself. It sends a request, gets JSON back and just shows it.
//
// How a request travels:
//   browser --HTTP--> server.cpp --function call--> TextEditor
//   browser <--JSON-- server.cpp <--EditResult----- TextEditor
//
// Only for use on your own computer (it listens on 127.0.0.1).
// ---------------------------------------------------------------
#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../src/editor.h"

using namespace std;

// ---------------------------------------------------------------
//  Limits that protect the program from huge or strange input
// ---------------------------------------------------------------
const int MAX_TEXT_LENGTH = 5000;           // longest text for one insert/replace
const int MAX_DOCUMENT_LENGTH = 200000;     // longest document
const int MAX_REQUEST_BYTES = 1000000;      // longest HTTP request we accept

// The one and only editor. The web page talks to this object.
TextEditor editor(SNAPSHOT_MODE);

// ---------------------------------------------------------------
//  Small helpers: JSON text, URL decoding, form parsing
// ---------------------------------------------------------------

// Turn a C++ string into a safe JSON string (with the quote marks).
string jsonString(const string &text) {
    string result = "\"";
    for (int i = 0; i < (int)text.size(); i++) {
        unsigned char c = (unsigned char)text[i];
        if (c == '"') {
            result += "\\\"";
        } else if (c == '\\') {
            result += "\\\\";
        } else if (c == '\n') {
            result += "\\n";
        } else if (c == '\r') {
            result += "\\r";
        } else if (c == '\t') {
            result += "\\t";
        } else if (c < 32) {
            const char *hex = "0123456789abcdef";
            result += "\\u00";
            result += hex[c / 16];
            result += hex[c % 16];
        } else {
            result += (char)c;
        }
    }
    result += "\"";
    return result;
}

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// "Hello%20World+%21" -> "Hello World !"
string urlDecode(const string &text) {
    string result = "";
    for (int i = 0; i < (int)text.size(); i++) {
        if (text[i] == '+') {
            result += ' ';
        } else if (text[i] == '%' && i + 2 < (int)text.size() &&
                   hexValue(text[i + 1]) >= 0 && hexValue(text[i + 2]) >= 0) {
            result += (char)(hexValue(text[i + 1]) * 16 + hexValue(text[i + 2]));
            i += 2;
        } else {
            result += text[i];
        }
    }
    return result;
}

// "position=5&text=Hi" -> {"position":"5", "text":"Hi"}
map<string, string> parseForm(const string &body) {
    map<string, string> values;
    int start = 0;
    while (start <= (int)body.size()) {
        int end = (int)body.find('&', start);
        if (end == (int)string::npos) {
            end = (int)body.size();
        }
        string pair = body.substr(start, end - start);
        int equals = (int)pair.find('=');
        if (equals != (int)string::npos) {
            values[urlDecode(pair.substr(0, equals))] = urlDecode(pair.substr(equals + 1));
        }
        start = end + 1;
    }
    return values;
}

// Read a whole number from the form. Returns false if it is missing
// or is not a plain whole number like 12 or -3.
bool readInt(const map<string, string> &form, const string &name, int &number) {
    map<string, string>::const_iterator found = form.find(name);
    if (found == form.end()) {
        return false;
    }
    string text = found->second;
    if (text.empty() || text.size() > 9) {
        return false;
    }
    int start = 0;
    if (text[0] == '-') {
        start = 1;
        if (text.size() == 1) {
            return false;
        }
    }
    for (int i = start; i < (int)text.size(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    number = atoi(text.c_str());
    return true;
}

// Only plain ASCII text and new lines are allowed (one byte = one character).
bool isPlainText(const string &text) {
    for (int i = 0; i < (int)text.size(); i++) {
        unsigned char c = (unsigned char)text[i];
        if (c > 126) return false;
        if (c < 32 && c != '\n') return false;
    }
    return true;
}

// ---------------------------------------------------------------
//  Building the JSON answer
// ---------------------------------------------------------------
string jsonStringList(const vector<string> &items) {
    string result = "[";
    for (int i = 0; i < (int)items.size(); i++) {
        if (i > 0) result += ",";
        result += jsonString(items[i]);
    }
    result += "]";
    return result;
}

// Every API answer has the same shape: result of the action + the full state.
string stateJson(bool ok, const string &message) {
    string json = "{";
    json += "\"ok\":" + string(ok ? "true" : "false") + ",";
    json += "\"message\":" + jsonString(message) + ",";
    json += "\"mode\":" + jsonString(editor.getMode() == SNAPSHOT_MODE ? "snapshot" : "inverse") + ",";
    json += "\"document\":" + jsonString(editor.getDocument()) + ",";
    json += "\"length\":" + to_string(editor.getLength()) + ",";
    json += "\"undoCount\":" + to_string(editor.getUndoCount()) + ",";
    json += "\"redoCount\":" + to_string(editor.getRedoCount()) + ",";
    json += "\"undoBytes\":" + to_string(editor.getUndoMemoryBytes()) + ",";
    json += "\"redoBytes\":" + to_string(editor.getRedoMemoryBytes()) + ",";
    json += "\"undoStack\":" + jsonStringList(editor.getUndoDescriptions()) + ",";   // top first
    json += "\"redoStack\":" + jsonStringList(editor.getRedoDescriptions());          // top first
    json += "}";
    return json;
}

// ---------------------------------------------------------------
//  The answer we will send back
// ---------------------------------------------------------------
struct Response {
    int status;
    string contentType;
    string body;
};

Response jsonResponse(int status, const string &json) {
    return {status, "application/json; charset=utf-8", json};
}

Response apiError(int status, const string &message) {
    return jsonResponse(status, stateJson(false, message));
}

Response fromResult(const EditResult &result) {
    return jsonResponse(200, stateJson(result.ok, result.message));
}

// ---------------------------------------------------------------
//  The API: one branch per button on the web page
// ---------------------------------------------------------------
Response handleApi(const string &method, const string &path, const string &body) {
    if (path == "/api/state") {
        return jsonResponse(200, stateJson(true, "Current state."));
    }
    if (method != "POST") {
        return apiError(405, "This action must be sent with POST.");
    }
    map<string, string> form = parseForm(body);

    if (path == "/api/insert") {
        int position;
        if (!readInt(form, "position", position)) {
            return apiError(400, "Invalid input: the position must be a whole number.");
        }
        string text = form["text"];
        if (!isPlainText(text)) {
            return apiError(400, "Invalid input: only plain English letters, digits, symbols and new lines are supported.");
        }
        if ((int)text.size() > MAX_TEXT_LENGTH) {
            return apiError(400, "Invalid input: text is too long (maximum " + to_string(MAX_TEXT_LENGTH) + " characters).");
        }
        if (editor.getLength() + (int)text.size() > MAX_DOCUMENT_LENGTH) {
            return apiError(400, "The document would become too large (maximum " + to_string(MAX_DOCUMENT_LENGTH) + " characters).");
        }
        return fromResult(editor.insertText(position, text));
    }

    if (path == "/api/delete") {
        int position, length;
        if (!readInt(form, "position", position) || !readInt(form, "length", length)) {
            return apiError(400, "Invalid input: position and length must be whole numbers.");
        }
        return fromResult(editor.deleteText(position, length));
    }

    if (path == "/api/replace") {
        int position, length;
        if (!readInt(form, "position", position) || !readInt(form, "length", length)) {
            return apiError(400, "Invalid input: position and length must be whole numbers.");
        }
        string text = form["text"];
        if (!isPlainText(text)) {
            return apiError(400, "Invalid input: only plain English letters, digits, symbols and new lines are supported.");
        }
        if ((int)text.size() > MAX_TEXT_LENGTH) {
            return apiError(400, "Invalid input: text is too long (maximum " + to_string(MAX_TEXT_LENGTH) + " characters).");
        }
        if (editor.getLength() + (int)text.size() > MAX_DOCUMENT_LENGTH) {
            return apiError(400, "The document would become too large (maximum " + to_string(MAX_DOCUMENT_LENGTH) + " characters).");
        }
        return fromResult(editor.replaceText(position, length, text));
    }

    if (path == "/api/clear") {
        return fromResult(editor.clearDocument());
    }
    if (path == "/api/undo") {
        return fromResult(editor.undo());
    }
    if (path == "/api/redo") {
        return fromResult(editor.redo());
    }
    if (path == "/api/mode") {
        string wanted = form["mode"];
        if (wanted == "snapshot") {
            return fromResult(editor.setMode(SNAPSHOT_MODE));
        }
        if (wanted == "inverse") {
            return fromResult(editor.setMode(INVERSE_MODE));
        }
        return apiError(400, "Invalid input: mode must be 'snapshot' or 'inverse'.");
    }
    return apiError(404, "Unknown API address: " + path);
}

// ---------------------------------------------------------------
//  Serving the web page files
// ---------------------------------------------------------------
bool readWholeFile(const string &path, string &content) {
    ifstream file(path.c_str(), ios::binary);
    if (!file) {
        return false;
    }
    ostringstream buffer;
    buffer << file.rdbuf();
    content = buffer.str();
    return true;
}

string contentTypeFor(const string &path) {
    int dot = (int)path.rfind('.');
    string ext = (dot == (int)string::npos) ? "" : path.substr(dot);
    if (ext == ".html") return "text/html; charset=utf-8";
    if (ext == ".css") return "text/css; charset=utf-8";
    if (ext == ".js") return "application/javascript; charset=utf-8";
    if (ext == ".csv") return "text/csv; charset=utf-8";
    if (ext == ".png") return "image/png";
    return "application/octet-stream";
}

// A file name is safe if it only has letters, digits, dot, dash, underscore.
bool isSafeFileName(const string &name) {
    if (name.empty() || name.find("..") != string::npos) {
        return false;
    }
    for (int i = 0; i < (int)name.size(); i++) {
        char c = name[i];
        bool good = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
        if (!good) return false;
    }
    return true;
}

Response handleFile(const string &path) {
    string filePath = "";
    if (path == "/" || path == "/index.html") {
        filePath = "frontend/index.html";
    } else if (path == "/style.css") {
        filePath = "frontend/style.css";
    } else if (path == "/script.js") {
        filePath = "frontend/script.js";
    } else if (path.compare(0, 9, "/results/") == 0 && isSafeFileName(path.substr(9))) {
        filePath = "results/" + path.substr(9);
    } else if (path.compare(0, 8, "/assets/") == 0 && isSafeFileName(path.substr(8))) {
        filePath = "assets/" + path.substr(8);
    }
    string content;
    if (filePath.empty() || !readWholeFile(filePath, content)) {
        return {404, "text/plain; charset=utf-8", "404 - file not found"};
    }
    return {200, contentTypeFor(filePath), content};
}

// ---------------------------------------------------------------
//  Reading one HTTP request from the network and answering it
// ---------------------------------------------------------------
string statusText(int status) {
    if (status == 200) return "OK";
    if (status == 400) return "Bad Request";
    if (status == 404) return "Not Found";
    if (status == 405) return "Method Not Allowed";
    return "Error";
}

void sendResponse(int client, const Response &response) {
    string head = "HTTP/1.1 " + to_string(response.status) + " " + statusText(response.status) + "\r\n";
    head += "Content-Type: " + response.contentType + "\r\n";
    head += "Content-Length: " + to_string(response.body.size()) + "\r\n";
    head += "Cache-Control: no-store\r\n";
    head += "Connection: close\r\n\r\n";
    string all = head + response.body;
    int sent = 0;
    while (sent < (int)all.size()) {
        int n = (int)send(client, all.data() + sent, all.size() - sent, 0);
        if (n <= 0) break;
        sent += n;
    }
}

// Find the value of "Content-Length" in the header text (0 if missing).
int findContentLength(const string &headers) {
    string lower = "";
    for (int i = 0; i < (int)headers.size(); i++) {
        lower += (char)tolower((unsigned char)headers[i]);
    }
    int pos = (int)lower.find("content-length:");
    if (pos == (int)string::npos) {
        return 0;
    }
    return atoi(lower.c_str() + pos + 15);
}

void handleClient(int client) {
    string request = "";
    char buffer[4096];
    int headerEnd = -1;

    // 1. read until the blank line that ends the headers
    while (headerEnd < 0) {
        int n = (int)recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0) return;
        request.append(buffer, n);
        headerEnd = (int)request.find("\r\n\r\n");
        if ((int)request.size() > MAX_REQUEST_BYTES) return;
    }

    string headers = request.substr(0, headerEnd);
    int contentLength = findContentLength(headers);
    if (contentLength < 0 || contentLength > MAX_REQUEST_BYTES) {
        sendResponse(client, apiError(400, "Request is too large."));
        return;
    }

    // 2. read the body (the part after the blank line)
    string body = request.substr(headerEnd + 4);
    while ((int)body.size() < contentLength) {
        int n = (int)recv(client, buffer, sizeof(buffer), 0);
        if (n <= 0) break;
        body.append(buffer, n);
    }

    // 3. first line looks like:  POST /api/insert HTTP/1.1
    istringstream firstLine(headers.substr(0, headers.find("\r\n")));
    string method, target, version;
    firstLine >> method >> target >> version;
    string path = target.substr(0, target.find('?'));

    // 4. decide: API call or file
    Response response;
    if (path.compare(0, 5, "/api/") == 0) {
        response = handleApi(method, path, body);
    } else if (method == "GET") {
        response = handleFile(path);
    } else {
        response = {405, "text/plain; charset=utf-8", "405 - method not allowed"};
    }
    sendResponse(client, response);
}

// ---------------------------------------------------------------
//  main: open the port and answer requests one after another
// ---------------------------------------------------------------
int main(int argc, char *argv[]) {
    int port = 8080;
    if (argc > 1) {
        port = atoi(argv[1]);
        if (port < 1024 || port > 65535) {
            cerr << "ERROR: please give a port between 1024 and 65535, for example: ./build/server 8080" << endl;
            return 1;
        }
    }

    // The server must be started from the project root so it can find frontend/.
    ifstream check("frontend/index.html");
    if (!check) {
        cerr << "ERROR: cannot find frontend/index.html." << endl;
        cerr << "Start the server from the project root folder (use ./run.sh)." << endl;
        return 1;
    }

    signal(SIGPIPE, SIG_IGN);   // do not crash if the browser closes early

    int listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener < 0) {
        cerr << "ERROR: could not create a network socket." << endl;
        return 1;
    }
    int yes = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1");   // this computer only
    address.sin_port = htons(port);
    for (int i = 0; i < 8; i++) address.sin_zero[i] = 0;

if (::bind(listener, (sockaddr *)&address, sizeof(address)) < 0) {
            cerr << "ERROR: port " << port << " is already in use." << endl;
        cerr << "Close the other server (Ctrl+C in its window) or choose another port:" << endl;
        cerr << "    ./run.sh 8090" << endl;
        return 1;
    }
    if (listen(listener, 16) < 0) {
        cerr << "ERROR: could not listen on the port." << endl;
        return 1;
    }

    cout << "Undo/Redo editor server is running." << endl;
    cout << "Open this address in your browser:  http://127.0.0.1:" << port << "/" << endl;
    cout << "Press Ctrl+C to stop the server." << endl;

    while (true) {
        int client = accept(listener, NULL, NULL);
        if (client < 0) {
            continue;
        }
        handleClient(client);
        close(client);
    }
    return 0;
}
