import type { TroubleshootItem } from '../types';

export const TROUBLESHOOTING_ITEMS: TroubleshootItem[] = [
  {
    id: 'ts-e0207',
    symptom: 'error[E0207]: unsupported attribute \'...\'',
    code: 'E0207',
    causes: [
      'An HTML attribute was placed on a Win32 control whose 17-bit capability mask forbids it (for example shield on <label>, placeholder on <button>, or readonly on <checkbox>).',
      'An attribute was applied to <input> with a type="..." that changes its underlying control kind (for example placeholder on <input type="checkbox">).',
    ],
    diagnose: 'Read the help line printed under the caret span or inspect controls[].caps via waml.exe --check --json file.waml.',
    fix: 'Remove the unsupported attribute or switch to the control tag that natively implements that Win32 message.',
    verify: 'Run waml.exe --check file.waml and confirm exit code 0 with zero E0207 diagnostics.',
    snippet: {
      label: 'Before / After (E0207)',
      code: `// Fails with E0207: shield is only valid on <button>
<label id="lbl" shield>Run as admin</label>

// Valid: native BCM_SETSHIELD on <button>
<button id="btn" shield onclick="elevateNow()">Run as admin</button>`,
    },
  },
  {
    id: 'ts-null',
    symptom: 'error[E0315] or error[E0316]: null assignment or unguarded nullable use',
    code: 'E0315 / E0316',
    causes: [
      'Assigning null to a non-nullable binding such as let name: string = null; (E0315).',
      'Using a nullable T? value in an expression or control update without unwrapping via ?? (E0316).',
    ],
    diagnose: 'Check the variable’s type annotation (T vs T?) on the declaration line reported by the compiler.',
    fix: 'Mark genuinely optional values with T? and unwrap them with ?? before passing to non-nullable operations.',
    verify: 'Run waml.exe --check --Werror file.waml.',
    snippet: {
      label: 'Unwrapping T? with ??',
      code: `let nick: string? = null;
let display: string = nick ?? "Guest";
greetingLbl.text = "Hello, " + display;`,
    },
  },
  {
    id: 'ts-embed',
    symptom: 'error[E0403]: embedded asset not found',
    code: 'E0403',
    causes: [
      'The file path after embed: does not exist relative to the .waml source file or current working directory.',
      'The program exceeded the embedded .rsrc RT_RCDATA budget (max 16 files or 2 MB total).',
    ],
    diagnose: 'Confirm the relative path from the directory containing your .waml file (for example embed:assets/logo.png).',
    fix: 'Place the PNG/JPG/BMP asset at the expected relative path or keep total embedded assets under 2 MB.',
    verify: 'Recompile and confirm the output .exe renders the image even after moving the .exe to another folder.',
  },
  {
    id: 'ts-threads',
    symptom: 'UI becomes unresponsive during HTTP/SQLite work, or control update does nothing from a worker',
    causes: [
      'Running blocking http.get() or heavy loops directly inside an onclick handler freezes the main Win32 message loop.',
      'Win32 HWND handles have strict thread affinity and must only be mutated on the main UI thread.',
    ],
    diagnose: 'Check whether blocking I/O runs inside an event handler or whether a worker function touches control properties directly.',
    fix: 'Move blocking work into a worker function passed to task.run(workFn, doneFn) and perform all control updates inside doneFn, which Waml marshals onto the UI thread via PostMessageW(WM_APP + 1).',
    verify: 'Drag the window while the background request runs; the UI stays responsive and updates cleanly when doneFn fires.',
    snippet: {
      label: 'Actor-safe background HTTP fetch',
      code: `function fetchRemote(): string {
  return http.get("https://httpbin.org/get");
}
function onFetched(body: string) {
  statusLbl.text = "Bytes: " + String(len(body));
}
function startFetch() {
  task.run(fetchRemote, onFetched);
}`,
    },
  },
  {
    id: 'ts-crash',
    symptom: 'waml crash: exception 0xC0000005 at app.waml:LINE',
    code: '0xC0000005',
    causes: [
      'Dereferencing a null or freed raw ptr via mem.read64() / mem.write64() or an invalid FFI pointer.',
      'Passing a mismatched argument count or pointer type into dynamic ffi.call().',
    ],
    diagnose: 'Waml’s Vectored Exception Handler automatically maps the ASLR-relocated instruction pointer (and up to 4 caller stack frames) through the embedded .rdata linetab back to the exact .waml line number.',
    fix: 'Inspect the reported line for raw pointer reads/writes or FFI calls. Guard raw pointers against 0 and prefer declarative extern "..." declarations over dynamic ffi.call().',
    verify: 'Recompile with --Werror and confirm the line runs cleanly without triggering RT_CRASH_HANDLER.',
  },
  {
    id: 'ts-fasm',
    symptom: 'FASM.EXE not found when running build.ps1',
    causes: [
      'Flat Assembler for Windows is not in PATH, FASM_EXE, FASM_DIR, or the default path.',
    ],
    diagnose: 'Check where FASM.EXE is extracted on your machine.',
    fix: 'Pass -FasmPath explicitly to build.ps1, or set the FASM_EXE or FASM_DIR environment variable.',
    verify: 'Run .\\build.ps1 -FasmPath C:\\fasm\\FASM.EXE and verify waml.exe (242,176 bytes) assembles and all test suites pass.',
  },
];

export const SNIPPETS = {
  build: `# Assemble waml.exe, run 39 ASM unit tests, compile 35 examples (--Werror),
# and execute CLI, GUI, daemon, WinHTTP, crash-trace, and compiler suites
powershell -ExecutionPolicy Bypass -File build.ps1

# Custom FASM path (also reads FASM_EXE, FASM_DIR, or PATH)
.\\build.ps1 -FasmPath C:\\fasm\\FASM.EXE

# Compile any .waml source file into a standalone PE64 executable
.\\waml.exe examples\\hello.waml -o build\\hello.exe
.\\build\\hello.exe`,

  hello: `<window title="Hello Waml" width=380 height=150>
  <label id="info" x=20 y=22 w=340 h=24>Welcome to Waml — native Win32!</label>
  <button x=20 y=64 w=150 h=34 onclick="sayHi()">Say Hello</button>
  <button x=190 y=64 w=150 h=34 onclick="close()">Quit</button>
</window>

<script>
  function sayHi() {
    alert("Hello from native x86-64 Win32!", "Waml");
    info.text = "Clicked! ComCtl v6 + DPI v2 active.";
  }
</script>`,

  autolayout: `<window title="Coordinate-Free Layout" width=400>
  <label>Project name:</label>
  <input id="proj" placeholder="waml-tool" />
  <row>
    <button onclick="createProj()">Create</button>
    <button onclick="close()">Cancel</button>
  </row>
  <progress value={{pct}} />
  <statusbar id="sb">Ready</statusbar>
</window>

<script>
  state pct: int = 35;
  function createProj() {
    pct = 100;
    sb.text = "Created " + proj.value;
  }
</script>`,

  todo: `<window title="Waml Tasks" width=460 height=340 resizable="true">
  <row>
    <input id="taskIn" placeholder="Add a task..." flex="1" />
    <button onclick="addTask()">Add</button>
  </row>
  <checkbox id="urgent">Mark urgent</checkbox>
  <listbox id="list" anchor="fill" ondblclick="removeTask()">
    <option>Inspect PE64 sections</option>
  </listbox>
  <row>
    <button onclick="removeTask()">Remove Selected</button>
    <button onclick="clearAll()">Clear All</button>
  </row>
  <statusbar id="sb">Tasks: {{count}}</statusbar>
</window>

<script>
  state count: int = 1;

  function addTask() {
    let txt: string = taskIn.value.trim();
    if (txt == "") { return; }
    if (urgent.checked) { txt = "[!] " + txt; }
    list.add(txt);
    taskIn.value = "";
    count = count + 1;
  }

  function removeTask() {
    if (list.index >= 0) {
      list.remove(list.index);
      count = count - 1;
    }
  }

  function clearAll() {
    if (confirm("Clear all tasks?", "Confirm")) {
      list.clear();
      count = 0;
    }
  }
</script>`,

  lifecycle: `<window title="Editor" width=640 height=420 resizable="true"
        onload="init()"
        onresize="relayout()"
        onkeydown="onKey()"
        ondrop="openDropped()"
        onclose="if (dirty) event.preventDefault();"
        onunload="cleanup()">
  <menu title="&File">
    <item title="Save" shortcut="Ctrl+S" onclick="saveDoc()" />
    <hr />
    <item title="Exit" onclick="close()" />
  </menu>
  <contextmenu>
    <item title="Clear" onclick="ed.value = ''; dirty = true;" />
  </contextmenu>
  <textarea id="ed" anchor="fill" oninput="dirty = true;"></textarea>
  <statusbar id="sb">Ready</statusbar>
</window>

<script>
  let dirty: bool = false;
  function init() { sb.text = "Loaded"; }
  function relayout() { sb.text = String(event.width) + "x" + String(event.height); }
  function onKey() { if (event.ctrl && event.key == 83) { saveDoc(); } }
  function openDropped() { ed.value = fs.read(event.file); dirty = false; }
  function saveDoc() { dirty = false; sb.text = "Saved"; }
  function cleanup() { console.log("Timers stopped before unload"); }
</script>`,

  dialogAndState: `<window title="Settings Host" width=360 height=160>
  <label>Active user: {{user}}</label>
  <button onclick="prefsDlg.open()">Edit Settings...</button>
</window>

<dialog id="prefsDlg" title="Preferences" width=340 height=175>
  <label>Editing: {{user}}</label>
  <input id="nameBox" placeholder="Enter display name..." />
  <row>
    <button onclick="applyName()">Save</button>
    <button onclick="prefsDlg.close()">Cancel</button>
  </row>
</dialog>

<script>
  state user: string = "Guest";
  function applyName() {
    let next: string = nameBox.value.trim();
    if (next != "") { user = next; }
    prefsDlg.close();
  }
</script>`,

  langTypes: `import "math_mod.waml" as math;

struct Task {
  title: string;
  priority: int;
  weight: float;
}

function summarize(tasks: Task[]): string {
  let buf: ptr = mem.alloc(64);
  defer mem.free(buf);

  let label: string? = null;
  let prefix: string = label ?? "Tasks";
  let sum: float = 0.0;

  for (let t of tasks) {
    if (t.priority <= 0) { continue; }
    sum = sum + t.weight;
  }
  return prefix + " (" + String(math.square(2)) + "): " + String(Math.round(sum));
}`,

  runtimeThreads: `function computeHeavy(): string {
  // Runs on an isolated Win32 worker thread with its own 64 KB TLS Hanson arena.
  // Escaping string return is promoted to G_HEAP before worker slab teardown.
  let raw: string = "  worker-result  ";
  return raw.trim().toUpperCase();
}

function onComplete(result: string) {
  // Marshaled safely onto the main Win32 UI thread via WM_APP + 1
  statusLbl.text = "Done: " + result;
}

function startJob() {
  task.run(computeHeavy, onComplete);
}`,

  sqlite: `function runDbDemo() {
  db.open("tasks.db");
  defer db.close();

  db.table("tasks", "id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL, priority INTEGER");
  if (db.version() == 0) { db.setVersion(1); }

  let row: map = {};
  row.set("title", "Verify PE32+ CheckSum");
  row.set("priority", 2);
  db.insert("tasks", row);

  let rows: array = db.findAll("tasks");
  console.log(json.stringify(rows));
}`,

  httpJson: `http.setHeader("Accept", "application/json");
let body: string = http.get("https://httpbin.org/get");
if (http.status() == 200) {
  let doc: map = json.parse(body);
  if (json.ok()) {
    console.log(json.getStr(doc, "url"));
  }
}
http.clearHeaders();`,

  ffi: `extern "kernel32.dll" function GetTickCount64(): int;
extern "kernel32.dll" function GetCurrentPid(): int as "GetCurrentProcessId";

let upMs: int = GetTickCount64();
let chosen: string = openFile("Text Files\\0*.txt\\0All\\0*.*\\0", "Open Document");
if (chosen != "") {
  let text: string = fs.read(chosen);
  info("Loaded " + String(len(text)) + " bytes (PID " + String(GetCurrentPid()) + ")", "Waml");
}`,

  daemonUac: `<window title="Service Admin" width=360 height=150>
  <label id="st">Running as standard user (asInvoker)</label>
  <button shield onclick="installSvc()">Install Windows Service</button>
</window>

<script>
  function installSvc() {
    if (!uac.isElevated()) {
      uac.elevate("--install");
      return;
    }
    daemon.install("WamlAgent", "Waml Background Agent");
    st.text = "Service installed.";
  }
</script>`,

  jsonCheck: `{
  "ok": true,
  "file": "examples\\\\tier3_opt_test.waml",
  "diagnostics": [],
  "controls": [
    { "id": "out", "kind": 0, "tag": "label", "caps": 2180, "line": 2 }
  ],
  "structs": [
    { "name": "Task", "line": 6, "fields": [{ "name": "title", "type": "string" }] }
  ],
  "functions": [
    { "name": "square", "ns": "math", "params": 1, "returnType": "int", "line": 0 }
  ],
  "symbols": [
    { "name": "tasks", "type": "array", "elemType": "struct", "structName": "Task", "nullable": false, "scope": 0, "line": 12 }
  ],
  "stats": { "folds": 14, "strengthReductions": 6 }
}`,

  toulminDiag: `error[E0207]: unsupported attribute 'shield'
   --> app.waml:2:19
    |
  2 |   <label id="lbl" shield>Ready</label>
    |                   ^^^^^^ not supported on <label>
    |
    = help: shield is only valid on <button>`,

  signing: `.\\waml.exe app.waml -o release\\MyApp.exe --icon app.ico --app "MyApp" --ver 1.0.0.0 --author "Your Name"
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /f cert.pfx /p YOUR_CERT_PASSWORD release\\MyApp.exe
signtool verify /pa /v release\\MyApp.exe`,
};
