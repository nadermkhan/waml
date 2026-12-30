import type { TroubleshootItem } from '../types';

export const TROUBLESHOOTING_ITEMS: TroubleshootItem[] = [
  {
    id: 'ts-e0207',
    symptom: 'error[E0207]: unsupported attribute \'...\'',
    code: 'E0207',
    causes: [
      'You placed an attribute on a control that does not support it (for example shield on <label>, placeholder on <button>, or readonly on <checkbox>).',
      'You set <input type="checkbox"> or <input type="button"> along with a text-box-only attribute such as placeholder.',
    ],
    diagnose: 'Read the help line printed directly beneath the caret span in the compiler output.',
    fix: 'Remove the attribute or switch to a control that supports it (see the UI Controls reference).',
    verify: 'Run waml --check app.waml and confirm zero E0207 errors.',
    snippet: {
      label: 'Before / After',
      code: `// Error E0207: shield is only valid on <button>
<label id="lbl" shield>Run as admin</label>

// Valid: native UAC shield badge on <button>
<button id="btn" shield onclick="elevateNow()">Run as admin</button>`,
    },
  },
  {
    id: 'ts-null',
    symptom: 'error[E0315] or error[E0316]: null safety error',
    code: 'E0315 / E0316',
    causes: [
      'Assigning null to a non-nullable variable such as let name: string = null; (E0315).',
      'Using a nullable T? variable directly without unwrapping it via ?? (E0316).',
    ],
    diagnose: 'Check whether the variable is declared with ? (nullable) or without ? (non-nullable).',
    fix: 'Mark genuinely optional bindings as T? and unwrap them with ?? before using them.',
    verify: 'Run waml --check --Werror app.waml.',
    snippet: {
      label: 'Unwrapping nullable values with ??',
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
      'The image file path after embed: does not exist relative to your .waml file or working directory.',
      'Your app exceeded the embedded asset limit (16 files or 2 MB total).',
    ],
    diagnose: 'Check the exact relative path after embed: (for example embed:assets/logo.png).',
    fix: 'Move the PNG/JPG/BMP asset into the expected folder or reduce total embedded asset size below 2 MB.',
    verify: 'Recompile, move the output .exe to another folder, and confirm the image still renders.',
  },
  {
    id: 'ts-threads',
    symptom: 'Window freezes during HTTP requests or heavy file reads',
    causes: [
      'Calling http.get(), process.run(), or large loops directly inside onclick blocks the UI message loop.',
      'Mutating UI controls directly from inside a worker function instead of the completion callback.',
    ],
    diagnose: 'Look for blocking calls inside onclick/onchange handlers.',
    fix: 'Run blocking work inside task.run(workFn, doneFn) and update controls exclusively inside doneFn.',
    verify: 'Drag the window while the request runs; the UI stays responsive and updates when doneFn fires.',
    snippet: {
      label: 'Non-blocking HTTP call',
      code: `function fetchRemote(): string {
  return http.get("https://httpbin.org/get");
}
function onFetched(body: string) {
  statusLbl.text = "Received " + String(body.length) + " bytes";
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
      'Reading or writing through a null or already-freed ptr from mem.alloc().',
      'Passing wrong argument types or counts to a dynamic ffi.call().',
    ],
    diagnose: 'Waml automatically prints the exact .waml filename and line number where the crash originated — no debug symbols or PDB files required.',
    fix: 'Inspect the reported line, guard raw pointers against 0, and prefer typed extern "..." declarations over dynamic ffi.call().',
    verify: 'Recompile with --Werror and re-run the failing action.',
  },
  {
    id: 'ts-path',
    symptom: 'waml is not recognized as the name of a cmdlet',
    causes: [
      'The folder containing waml.exe has not been added to your Windows User PATH, or you need to open a new terminal after adding it.',
    ],
    diagnose: 'Run Get-Command waml in a fresh PowerShell window.',
    fix: 'Run the PATH setup snippet on the Download & Install page, then restart your terminal or VS Code.',
    verify: 'Run waml --version and confirm it prints Waml v3.0.',
  },
];

export const SNIPPETS = {
  installPowershell: `# 1. Create a folder for Waml and download waml.exe from GitHub Releases
New-Item -ItemType Directory -Force "$env:LOCALAPPDATA\\Waml" | Out-Null
Invoke-WebRequest "https://github.com/nadermkhan/waml/releases/latest/download/waml.exe" \`
  -OutFile "$env:LOCALAPPDATA\\Waml\\waml.exe"

# 2. Add Waml to your User PATH (restart terminal once afterward)
$dir = "$env:LOCALAPPDATA\\Waml"
$cur = [Environment]::GetEnvironmentVariable("Path", "User")
if ($cur -notlike "*$dir*") {
  [Environment]::SetEnvironmentVariable("Path", "$cur;$dir", "User")
}

# 3. Verify installation in a new PowerShell window
waml --version`,

  installVscode: `# Download or clone the VS Code extension from the repo and install it
git clone https://github.com/nadermkhan/waml.git
cd waml\\vscode-waml
npm install
npm run package
code --install-extension waml-lang-3.0.0.vsix`,

  firstHello: `<window title="Hello Waml" width=380 height=160>
  <label id="info">Click the button below to test native Windows UI.</label>
  <row>
    <button onclick="sayHi()">Say Hello</button>
    <button onclick="close()">Quit</button>
  </row>
</window>

<script>
  function sayHi() {
    alert("Hello from your standalone Windows app!", "Waml");
    info.text = "Clicked! Ready to build more.";
  }
</script>`,

  compileHello: `# Compile hello.waml into a standalone hello.exe
waml hello.waml

# Run your app (no runtime or DLLs needed)
.\\hello.exe`,

  packageRelease: `# Package with custom icon, product name, version, and author metadata
waml app.waml -o dist\\MyApp.exe \`
  --icon app.ico \`
  --app "MyApp" \`
  --ver 1.0.0.0 \`
  --author "Your Name" \`
  --desc "Native Windows desktop utility" \`
  --Werror`,

  quickTaste: `<window title="Quick Counter" width=440 height=180 theme="dark">
  <label>Progress: {{count}}%</label>
  <progress value={{count}} />
  <row>
    <button onclick="add()">+25%</button>
    <button onclick="count = 0;">Reset</button>
    <button onclick="close()">Quit</button>
  </row>
</window>

<script>
  state count: int = 25;

  function add() {
    if (count < 100) {
      count = count + 25;
    }
  }
</script>`,

  tutReactive: `<window title="Workspace Preferences" width=400 height=200 theme="dark">
  <label>Signed in as: {{userName}}</label>
  <label>Auto-save interval: {{intervalSec}}s</label>
  <progress value={{intervalSec}} />
  <row>
    <button onclick="settingsDlg.open()">Edit Preferences...</button>
    <button onclick="close()">Close</button>
  </row>
</window>

<dialog id="settingsDlg" title="Edit Preferences" width=360 height=215>
  <label>Display name:</label>
  <input id="nameBox" placeholder="Enter your name..." />

  <label>Auto-save seconds (10–100):</label>
  <slider id="secSlider" value=30 onchange="intervalSec = secSlider.value;" />

  <row>
    <button onclick="savePrefs()">Save</button>
    <button onclick="settingsDlg.close()">Cancel</button>
  </row>
</dialog>

<script>
  state userName: string = "Guest";
  state intervalSec: int = 30;

  function savePrefs() {
    let next: string = nameBox.value.trim();
    if (next == "") {
      warn("Please enter a display name.", "Preferences");
      nameBox.focus();
      return;
    }
    userName = next;
    settingsDlg.close();
  }
</script>`,

  lifecycle: `<window title="Notes" width=600 height=400 resizable="true"
        onload="onReady()"
        onresize="onResize()"
        onkeydown="onKey()"
        ondrop="onDropFile()"
        onclose="if (dirty) event.preventDefault();"
        onunload="onExit()">
  <menu title="&File">
    <item title="Save" shortcut="Ctrl+S" onclick="saveNow()" />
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
  function onReady() { sb.text = "Ready — drop any text file here"; }
  function onResize() { sb.text = String(event.width) + " x " + String(event.height); }
  function onKey() { if (event.ctrl && event.key == 83) { saveNow(); } }
  function onDropFile() { ed.value = fs.read(event.file); dirty = false; }
  function saveNow() { dirty = false; sb.text = "Saved"; }
  function onExit() { console.log("Window closing cleanly"); }
</script>`,

  langFull: `import "math_mod.waml" as math;

struct Order {
  item: string;
  qty: int;
  unitPrice: float;
}

function calcTotal(orders: Order[], coupon: string?): string {
  // Always closes resources automatically on early return or normal exit
  db.open(":memory:");
  defer db.close();

  // Null safety: unwrap T? with ?? before using it
  let code: string = coupon ?? "NONE";
  let total: float = 0.0;

  for (let o of orders) {
    if (o.qty <= 0) { continue; }
    total = total + (o.unitPrice * o.qty);
  }

  if (code == "SAVE10") {
    total = total * 0.9;
  }

  return "Total (" + code + "): $" + String(Math.round(total)) + " [bonus=" + String(math.square(2)) + "]";
}`,

  concurrencyRun: `<window title="Background Downloader" width=480 height=220 theme="dark">
  <label>Result: {{status}}</label>
  <button id="goBtn" onclick="startJob()">Fetch Remote JSON</button>
</window>

<script>
  state status: string = "Idle";

  function downloadWorker(): string {
    // Runs off the UI thread — safe for blocking HTTP, SQLite, or file I/O
    let body: string = http.get("https://httpbin.org/uuid");
    let doc: map = json.parse(body);
    if (json.ok()) {
      return json.getStr(doc, "uuid");
    }
    return "Parse error";
  }

  function onFinished(uuid: string) {
    // Automatically runs back on the UI thread — safe to update widgets and state
    status = "UUID: " + uuid;
    goBtn.enable();
  }

  function startJob() {
    goBtn.disable();
    status = "Downloading in background...";
    task.run(downloadWorker, onFinished);
  }
</script>`,

  concurrencySpawn: `// Run two independent jobs in parallel and collect both results
function jobA(): string {
  task.sleep(150);
  return "report-a.csv".toUpperCase();
}

function jobB(): int {
  task.sleep(150);
  return 42;
}

function runParallel() {
  let hA: int = task.spawn(jobA);
  let hB: int = task.spawn(jobB);

  let fileA: string = task.joinStr(hA);
  let countB: int = task.join(hB);
  console.log(fileA + " -> " + String(countB));
}`,

  sqliteGuide: `function manageTasks() {
  db.open("app.db");
  defer db.close();

  db.table("tasks", "id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL, priority INTEGER");
  if (db.version() == 0) {
    db.setVersion(1);
  }

  // Transaction + parameterized insert
  db.begin();
  let row: map = {};
  row.set("title", "Ship v1.0");
  row.set("priority", 2);
  db.insert("tasks", row);
  db.commit();

  // Prepared query with parameter binding
  let stmt: int = db.prepare("SELECT title, priority FROM tasks WHERE priority >= ?;");
  defer db.finalize(stmt);
  db.bindInt(stmt, 1, 2);

  while (db.step(stmt) == 1) {
    console.log(db.colText(stmt, 0) + " (p=" + String(db.colInt(stmt, 1)) + ")");
  }
}`,

  httpJsonGuide: `// GET + JSON parsing
http.setHeader("Accept", "application/json");
let body: string = http.get("https://httpbin.org/get");
if (http.status() == 200) {
  let doc: map = json.parse(body);
  if (json.ok()) {
    console.log("URL: " + json.getStr(doc, "url"));
  }
}

// POST JSON payload
let payload: map = {};
payload.set("project", "waml");
payload.set("stars", 100);
let reply: string = http.post("https://httpbin.org/post", json.stringify(payload));
console.log("POST status: " + String(http.status()) + " (" + String(reply.length) + " bytes)");
http.clearHeaders();`,

  osGuide: `<console />
<script>
  let args: string[] = env.args();
  let user: string = env.get("USERNAME");
  console.log("Hello " + user + " (" + String(args.length) + " args)");

  // Files & directories
  if (!fs.exists("out")) {
    fs.mkdir("out");
  }
  fs.write("out\\hello.txt", "Saved from Waml!");

  let files: string[] = fs.listDir("out");
  for (let f of files) {
    console.log("  file: " + f);
  }

  // Clipboard & child process output
  let gitVer: string = process.run("git --version");
  clipboard.set(gitVer.trim());
  console.log("Copied to clipboard: " + clipboard.get());
</script>`,

  ffiGuide: `// Call any Windows or custom C DLL function with compile-time type checking
extern "kernel32.dll" function GetTickCount64(): int;
extern "kernel32.dll" function GetPid(): int as "GetCurrentProcessId";

let picked: string = openFile();
if (picked.length > 0) {
  let text: string = fs.read(picked);
  info("Read " + String(text.length) + " bytes (PID " + String(GetPid()) + ")", "File Info");
}`,

  diagSample: `error[E0207]: unsupported attribute 'shield'
   --> app.waml:2:19
    |
  2 |   <label id="lbl" shield>Ready</label>
    |                   ^^^^^^ not supported on <label>
    |
    = help: shield is only valid on <button>`,

  jsonCheck: `waml --check --json app.waml`,

  signing: `waml app.waml -o release\\MyApp.exe --icon app.ico --app "MyApp" --ver 1.0.0.0 --author "Your Name"
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /f cert.pfx /p YOUR_CERT_PASSWORD release\\MyApp.exe
signtool verify /pa /v release\\MyApp.exe`,
};
