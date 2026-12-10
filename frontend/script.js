// script.js
// ---------------------------------------------------------------
// IMPORTANT: this file contains NO undo/redo logic and does NOT edit
// the text itself. Every button sends an HTTP request to the C++
// backend (backend/server.cpp). The C++ TextEditor does the work and
// answers with JSON. This file only shows that answer.
// ---------------------------------------------------------------
"use strict";

const el = (id) => document.getElementById(id);

let currentOp = "insert";     // which tab is selected: insert / delete / replace

// ---------------------------------------------------------------
//  Talking to the C++ backend
// ---------------------------------------------------------------
async function callBackend(path, params) {
  const options = { method: params ? "POST" : "GET" };
  if (params) {
    options.headers = { "Content-Type": "application/x-www-form-urlencoded" };
    options.body = new URLSearchParams(params).toString();
  }
  let response;
  try {
    response = await fetch(path, options);
  } catch (error) {
    showBackendDown();
    return null;
  }
  hideBanner();
  try {
    return await response.json();
  } catch (error) {
    showStatus(false, "The backend sent an answer the page could not read.");
    return null;
  }
}

function showBackendDown() {
  const banner = el("banner");
  banner.innerHTML = "The C++ backend is not reachable. Start it from the project folder with <code>./run.sh</code>, then open <code>http://127.0.0.1:8080/</code> in your browser.";
  banner.classList.remove("hidden");
  showStatus(false, "Backend unavailable: nothing was changed.");
}

function hideBanner() {
  el("banner").classList.add("hidden");
}

// ---------------------------------------------------------------
//  Showing the answer
// ---------------------------------------------------------------
function showStatus(ok, message) {
  const box = el("status");
  box.className = "status " + (ok ? "ok" : "err");
  box.textContent = "";
  const label = document.createElement("strong");
  label.textContent = ok ? "Done." : "Not done.";
  box.appendChild(label);
  box.appendChild(document.createTextNode(message));
}

function formatBytes(bytes) {
  if (bytes < 1024) return bytes + " bytes";
  if (bytes < 1024 * 1024) return (bytes / 1024).toFixed(1) + " KB";
  return (bytes / (1024 * 1024)).toFixed(1) + " MB";
}

function fillStack(listId, items, emptyText) {
  const list = el(listId);
  list.textContent = "";
  if (items.length === 0) {
    const li = document.createElement("li");
    li.className = "empty";
    li.textContent = emptyText;
    list.appendChild(li);
    return;
  }
  items.forEach((text, index) => {
    const li = document.createElement("li");
    if (index === 0) {
      li.className = "top-item";
      const badge = document.createElement("span");
      badge.className = "top-badge";
      badge.textContent = "TOP";
      li.appendChild(badge);
    }
    li.appendChild(document.createTextNode(text));
    list.appendChild(li);
  });
}

// Show everything the backend told us.
function render(state) {
  const doc = el("doc");
  doc.value = state.document;
  el("count").textContent = state.length.toLocaleString() + (state.length === 1 ? " character" : " characters");

  const snapshot = state.mode === "snapshot";
  el("modeSnapshot").classList.toggle("active", snapshot);
  el("modeInverse").classList.toggle("active", !snapshot);
  el("modeSnapshot").setAttribute("aria-checked", snapshot);
  el("modeInverse").setAttribute("aria-checked", !snapshot);
  el("modePill").textContent = snapshot ? "snapshot-based" : "inverse-operation-based";
  el("stackNote").textContent = snapshot
    ? "Each entry is a full copy of the document, saved before an edit. Undo restores the top copy."
    : "Each entry is a small operation that reverses an edit. Undo applies the top operation.";

  el("undoCount").textContent = state.undoCount;
  el("redoCount").textContent = state.redoCount;
  fillStack("undoList", state.undoStack, "empty: nothing to undo");
  fillStack("redoList", state.redoStack, "empty: nothing to redo");
  el("undoBytes").textContent = "Memory used by this stack: " + formatBytes(state.undoBytes);
  el("redoBytes").textContent = "Memory used by this stack: " + formatBytes(state.redoBytes);
}

async function sendAction(path, params) {
  const state = await callBackend(path, params || {});
  if (!state) return;
  render(state);
  showStatus(state.ok, state.message);
}

// ---------------------------------------------------------------
//  Buttons
// ---------------------------------------------------------------
function selectTab(op) {
  currentOp = op;
  document.querySelectorAll(".tab").forEach((tab) => {
    const active = tab.dataset.op === op;
    tab.classList.toggle("active", active);
    tab.setAttribute("aria-selected", active);
  });
  el("lengthField").classList.toggle("hidden", op === "insert");
  el("textField").classList.toggle("hidden", op === "delete");
  el("textField").firstChild.textContent = op === "insert" ? "Text to insert" : "New text";
  el("apply").textContent = op === "insert" ? "Insert text" : op === "delete" ? "Delete text" : "Replace text";
}

function applyEdit() {
  const position = el("position").value.trim();
  const length = el("length").value.trim();
  const text = el("text").value;
  if (currentOp === "insert") {
    sendAction("/api/insert", { position: position, text: text });
  } else if (currentOp === "delete") {
    sendAction("/api/delete", { position: position, length: length });
  } else {
    sendAction("/api/replace", { position: position, length: length, text: text });
  }
}

// When the user clicks or selects inside the document, copy the caret
// position / selection into the boxes. (Only fills boxes; no editing.)
function copySelectionToFields() {
  const doc = el("doc");
  const start = doc.selectionStart;
  const end = doc.selectionEnd;
  el("position").value = start;
  if (end > start) {
    el("length").value = end - start;
  }
  el("selInfo").textContent = end > start
    ? "Selected " + (end - start) + " character(s) starting at position " + start + "."
    : "Caret at position " + start + ".";
}

function chooseMode(mode) {
  sendAction("/api/mode", { mode: mode });
}

// ---------------------------------------------------------------
//  Comparison dashboard (reads results/results.csv, display only)
// ---------------------------------------------------------------
function parseCsv(text) {
  const lines = text.trim().split(/\r?\n/);
  const names = lines[0].split(",");
  return lines.slice(1).map((line) => {
    const cells = line.split(",");
    const row = {};
    names.forEach((name, i) => { row[name] = cells[i]; });
    return row;
  });
}

function formatMs(value) {
  const number = Number(value);
  if (number >= 100) return number.toFixed(0);
  if (number >= 1) return number.toFixed(2);
  return number.toFixed(3);
}

function buildResults(rows) {
  const pairs = {};                       // key "size|edits" -> {snapshot, inverse}
  rows.forEach((row) => {
    const key = row.doc_size + "|" + row.num_edits;
    if (!pairs[key]) pairs[key] = {};
    pairs[key][row.mode] = row;
  });
  const keys = Object.keys(pairs);

  // table
  const body = document.querySelector("#resultsTable tbody");
  body.textContent = "";
  keys.forEach((key) => {
    const s = pairs[key].snapshot;
    const v = pairs[key].inverse;
    if (!s || !v) return;
    const tr = document.createElement("tr");
    const cells = [
      [Number(s.doc_size).toLocaleString(), ""],
      [s.num_edits, ""],
      [formatMs(s.total_ms), Number(s.total_ms) < Number(v.total_ms) ? "win" : ""],
      [formatMs(v.total_ms), Number(v.total_ms) < Number(s.total_ms) ? "win" : ""],
      [formatBytes(Number(s.undo_stack_bytes)), Number(s.undo_stack_bytes) < Number(v.undo_stack_bytes) ? "win" : ""],
      [formatBytes(Number(v.undo_stack_bytes)), Number(v.undo_stack_bytes) < Number(s.undo_stack_bytes) ? "win" : ""],
      [s.correct === "yes" && v.correct === "yes" ? "yes" : "NO", s.correct === "yes" && v.correct === "yes" ? "yes" : "no"]
    ];
    cells.forEach(([text, cls]) => {
      const td = document.createElement("td");
      td.textContent = text;
      if (cls) td.className = cls;
      tr.appendChild(td);
    });
    body.appendChild(tr);
  });

  // findings (numbers come from the CSV, the sentences are fixed)
  const list = el("findings");
  list.textContent = "";
  const add = (text) => {
    const li = document.createElement("li");
    li.textContent = text;
    list.appendChild(li);
  };
  const big = pairs["1000000|100"];
  const small = pairs["100|100"];
  const allCorrect = rows.every((r) => r.correct === "yes");
  add(allCorrect
    ? "Correctness: in every benchmark run both approaches restored the starting text after undo-all, the edited text after redo-all, and ended with identical text."
    : "Correctness: at least one benchmark run was NOT correct. Check results/results.csv.");
  if (big && big.snapshot && big.inverse) {
    add("Memory: for a document of 1,000,000 characters and 100 edits, the snapshot undo stack held " +
        formatBytes(Number(big.snapshot.undo_stack_bytes)) + " while the inverse-operation stack held only " +
        formatBytes(Number(big.inverse.undo_stack_bytes)) + ". Snapshot memory grows with (document size \u00d7 edits); inverse memory grows only with the size of the edits.");
    add("Runtime: in the same case the whole edit, undo-all, redo-all sequence took " +
        formatMs(big.snapshot.total_ms) + " ms with snapshots and " + formatMs(big.inverse.total_ms) +
        " ms with inverse operations, because every snapshot copies the whole document.");
  }
  if (small && small.snapshot && small.inverse) {
    const faster = Number(small.snapshot.total_ms) < Number(small.inverse.total_ms) ? "snapshot" : "inverse-operation";
    add("Small documents: for 100 characters and 100 edits the " + faster + " approach was faster (" +
        formatMs(small.snapshot.total_ms) + " ms vs " + formatMs(small.inverse.total_ms) +
        " ms). Both are tiny, so for short documents the simpler snapshot code is perfectly fine.");
  }
  add("Recommendation: use inverse operations for large documents or long histories; snapshots are a good, simple choice for short documents.");
}

async function loadResults() {
  try {
    const response = await fetch("/results/results.csv");
    if (!response.ok) throw new Error("missing");
    buildResults(parseCsv(await response.text()));
  } catch (error) {
    el("findings").textContent = "";
    const li = document.createElement("li");
    li.textContent = "results.csv not found. Run ./benchmark.sh to create it.";
    el("findings").appendChild(li);
  }
}

// ---------------------------------------------------------------
//  Start
// ---------------------------------------------------------------
function start() {
  if (location.protocol === "file:") {
    const banner = el("banner");
    banner.innerHTML = "This page was opened as a file. Run <code>./run.sh</code> in the project folder and open <code>http://127.0.0.1:8080/</code> instead.";
    banner.classList.remove("hidden");
    return;
  }
  document.querySelectorAll(".tab").forEach((tab) => {
    tab.addEventListener("click", () => selectTab(tab.dataset.op));
  });
  el("apply").addEventListener("click", applyEdit);
  el("undoBtn").addEventListener("click", () => sendAction("/api/undo"));
  el("redoBtn").addEventListener("click", () => sendAction("/api/redo"));
  el("clearBtn").addEventListener("click", () => sendAction("/api/clear"));
  el("modeSnapshot").addEventListener("click", () => chooseMode("snapshot"));
  el("modeInverse").addEventListener("click", () => chooseMode("inverse"));
  ["select", "mouseup", "keyup"].forEach((name) => el("doc").addEventListener(name, copySelectionToFields));

  selectTab("insert");
  callBackend("/api/state").then((state) => {
    if (state) {
      render(state);
      showStatus(true, "Connected to the C++ editor. Insert some text to begin.");
    }
  });
  loadResults();
}

start();
