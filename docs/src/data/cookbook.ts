import type { CookbookExample } from '../types';

export const COOKBOOK_EXAMPLES: CookbookExample[] = [
  {
    id: 'ex-notepad',
    category: 'Desktop UI',
    title: 'Mini Notepad with shortcuts, drag-and-drop, and unsaved prompt',
    summary:
      'A complete resizable text editor with File menus, Ctrl+S / Ctrl+O native keyboard shortcuts, right-click context menu, drag-and-drop file loading, and unsaved-changes protection on close.',
    filename: 'notepad.waml',
    compileCmd: 'waml notepad.waml -o Notepad.exe --app "Mini Notepad" --ver 1.0.0.0',
    highlights: ['resizable="true" + anchor="fill"', 'shortcut="Ctrl+S" & Ctrl+O', 'ondrop file loading', 'onclose unsaved veto'],
    code: `<window title="Mini Notepad" width=680 height=480 resizable="true"
        ondrop="openDropped()"
        onclose="confirmExit()">
  <menu title="&File">
    <item title="Open..." shortcut="Ctrl+O" onclick="browseOpen()" />
    <item title="Save" shortcut="Ctrl+S" onclick="saveCurrent()" />
    <item title="Save As..." shortcut="Ctrl+Shift+S" onclick="browseSave()" />
    <hr />
    <item title="Exit" onclick="close()" />
  </menu>

  <menu title="&Edit">
    <item title="Copy All" onclick="copyAll()" />
    <item title="Clear" onclick="clearEditor()" />
  </menu>

  <contextmenu>
    <item title="Copy All" onclick="copyAll()" />
    <item title="Paste Clipboard" onclick="pasteText()" />
    <hr />
    <item title="Clear Document" onclick="clearEditor()" />
  </contextmenu>

  <row>
    <input id="filePath" value="notes.txt" placeholder="File path..." flex="1" />
    <button onclick="loadPath()">Open</button>
    <button onclick="saveCurrent()">Save</button>
  </row>

  <textarea id="editor" anchor="fill" oninput="markDirty()">Drop any text file onto this window or start typing...</textarea>
  <label id="statusLbl">Status: {{statusText}}</label>
</window>

<script>
  state statusText: string = "Untitled";
  let dirty: bool = false;

  function markDirty() {
    dirty = true;
    statusText = filePath.value + " (modified)";
  }

  function loadPath() {
    let p: string = filePath.value.trim();
    if (p == "" || !fs.exists(p)) {
      warn("File not found: " + p, "Mini Notepad");
      return;
    }
    let data: string = fs.read(p);
    editor.value = data;
    dirty = false;
    window.title = "Mini Notepad - " + p;
    statusText = "Loaded " + String(data.length) + " bytes";
  }

  function saveCurrent() {
    let p: string = filePath.value.trim();
    if (p == "") {
      browseSave();
      return;
    }
    let content: string = editor.value;
    fs.write(p, content);
    dirty = false;
    window.title = "Mini Notepad - " + p;
    statusText = "Saved " + String(content.length) + " bytes";
  }

  function browseOpen() {
    let p: string = openFile();
    if (p.length > 0) {
      filePath.value = p;
      loadPath();
    }
  }

  function browseSave() {
    let p: string = saveFile();
    if (p.length > 0) {
      filePath.value = p;
      saveCurrent();
    }
  }

  function openDropped() {
    filePath.value = event.file;
    loadPath();
  }

  function copyAll() {
    clipboard.set(editor.value);
    statusText = "Copied to clipboard";
  }

  function pasteText() {
    editor.value = editor.value + clipboard.get();
    markDirty();
  }

  function clearEditor() {
    editor.value = "";
    markDirty();
  }

  function confirmExit() {
    if (dirty && !confirm("You have unsaved changes. Quit anyway?", "Unsaved Changes")) {
      event.preventDefault();
    }
  }
</script>`,
  },
  {
    id: 'ex-sqlite-notes',
    category: 'Database',
    title: 'Persistent SQLite Notes & Tasks Manager',
    summary:
      'Stores tasks in a local SQLite database with automatic schema versioning, parameterized inserts, prepared queries, priority tagging, and JSON export to clipboard.',
    filename: 'task-manager.waml',
    compileCmd: 'waml task-manager.waml -o TaskManager.exe --app "Task Manager"',
    highlights: ['db.open + db.table + db.version', 'Parameterized db.insert & db.prepare', 'JSON export to clipboard', 'Zero external DB drivers'],
    code: `<window title="Waml Task Manager" width=580 height=420 resizable="true"
        onload="loadTasks()"
        onunload="db.close()">
  <label>Tasks saved in tasks.db: {{taskCount}} (schema v{{schemaVer}})</label>
  <row>
    <input id="taskIn" placeholder="Write release notes..." flex="1" />
    <select id="prioBox" value=1>
      <option>Low</option>
      <option>Normal</option>
      <option>High</option>
    </select>
    <button onclick="addTask()">Add</button>
  </row>

  <listbox id="tasks" anchor="fill" onchange="onSelect()" ondblclick="deleteSelected()" />

  <row>
    <button onclick="deleteSelected()">Delete Selected</button>
    <button onclick="exportJson()">Copy JSON</button>
    <button onclick="close()">Quit</button>
  </row>
  <statusbar id="sb">Ready</statusbar>
</window>

<script>
  state taskCount: int = 0;
  state schemaVer: int = 1;
  let rowIds: array = [];

  function initDb() {
    db.open("tasks.db");
    db.table("tasks", "id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL, priority INTEGER NOT NULL");
    if (db.version() == 0) {
      db.setVersion(1);
    }
    schemaVer = db.version();
  }

  function loadTasks() {
    initDb();
    tasks.clear();
    rowIds.clear();

    let stmt: int = db.prepare("SELECT id, title, priority FROM tasks ORDER BY priority DESC, id ASC;");
    defer db.finalize(stmt);

    while (db.step(stmt) == 1) {
      let id: int = db.colInt(stmt, 0);
      let title: string = db.colText(stmt, 1);
      let prio: int = db.colInt(stmt, 2);
      let prefix: string = "[Normal] ";
      if (prio == 2) { prefix = "[HIGH] "; }
      if (prio == 0) { prefix = "[Low] "; }
      rowIds.push(id);
      tasks.add(prefix + title);
    }
    taskCount = db.count("tasks");
  }

  function addTask() {
    let title: string = taskIn.value.trim();
    if (title == "") {
      beep();
      taskIn.focus();
      return;
    }
    let row: map = {};
    row.set("title", title);
    row.set("priority", prioBox.index);
    db.insert("tasks", row);

    taskIn.value = "";
    loadTasks();
    taskIn.focus();
  }

  function onSelect() {
    if (tasks.index >= 0) {
      sb.text = "Selected row id=" + String(rowIds[tasks.index]);
    }
  }

  function deleteSelected() {
    let idx: int = tasks.index;
    if (idx < 0) {
      warn("Select a task to delete.", "Task Manager");
      return;
    }
    if (confirm("Delete the selected task?", "Confirm Delete")) {
      db.deleteById("tasks", rowIds[idx]);
      loadTasks();
    }
  }

  function exportJson() {
    let rows: array = db.findAll("tasks");
    clipboard.set(json.stringify(rows));
    info("Copied " + String(rows.length) + " task(s) as JSON to clipboard.", "Exported");
  }
</script>`,
  },
  {
    id: 'ex-rest-client',
    category: 'Networking',
    title: 'Dark Mode REST API Client with Background Workers',
    summary:
      'Fetches live JSON endpoints over HTTPS in a background thread so the window never freezes, displays status codes, and parses fields cleanly in Windows 11 Dark Mode.',
    filename: 'rest-client.waml',
    compileCmd: 'waml rest-client.waml -o RestClient.exe --app "REST Client"',
    highlights: ['theme="dark" Windows 11 Dark Mode', 'Non-blocking task.run worker', 'HTTPS http.get + custom headers', 'json.parse + json.ok()'],
    code: `<window title="Waml REST Client" width=640 height=440 resizable="true" theme="dark">
  <label>Endpoint URL:</label>
  <row>
    <input id="urlBox" value="https://httpbin.org/get" placeholder="https://api.example.com/..." flex="1" />
    <button id="sendBtn" onclick="sendRequest()">Send GET</button>
  </row>

  <label>Parsed summary: {{summary}}</label>
  <textarea id="outBox" anchor="fill" readonly>Click Send GET to fetch JSON...</textarea>
  <statusbar id="sb">Ready</statusbar>
</window>

<script>
  state summary: string = "Idle";
  let activeUrl: string = "";

  function fetchWorker(): string {
    http.clearHeaders();
    http.setHeader("Accept", "application/json");
    return http.get(activeUrl);
  }

  function onResponse(body: string) {
    sendBtn.enable();
    let code: int = http.status();
    if (code == 0) {
      sb.text = "Network error";
      summary = "WinHTTP error code " + String(http.error());
      outBox.value = "Request failed with Win32 code " + String(http.error());
      return;
    }

    sb.text = "HTTP " + String(code) + " (" + String(body.length) + " bytes)";
    outBox.value = body;

    let doc: map = json.parse(body);
    if (json.ok()) {
      let origin: string = json.getStr(doc, "origin");
      let url: string = json.getStr(doc, "url");
      summary = "origin=" + origin + " | url=" + url;
    } else {
      summary = "Non-JSON response";
    }
  }

  function sendRequest() {
    let target: string = urlBox.value.trim();
    if (target == "") { return; }
    activeUrl = target;
    sendBtn.disable();
    sb.text = "Fetching...";
    summary = "Waiting for response...";
    task.run(fetchWorker, onResponse);
  }
</script>`,
  },
  {
    id: 'ex-canvas-dash',
    category: 'Graphics',
    title: '2D Canvas Live Chart Dashboard with Embedded Logo',
    summary:
      'Draws a live animated bar chart on a flicker-free <canvas>, bundles a PNG logo straight inside the executable with embed:, and supports right-click actions.',
    filename: 'metrics-dash.waml',
    compileCmd: 'waml metrics-dash.waml -o MetricsDash.exe',
    highlights: ['Double-buffered <canvas> drawing', 'Single-EXE embed:logo.png', 'Live <timer> updates', '<contextmenu> right-click menu'],
    code: `<window title="Live Metrics" width=520 height=340 theme="dark" onload="renderChart()">
  <contextmenu>
    <item title="Randomize Now" onclick="sampleAndDraw()" />
    <hr />
    <item title="Quit" onclick="close()" />
  </contextmenu>

  <img id="brand" src="embed:logo.png" x=16 y=16 w=40 h=40 />
  <label x=68 y=24 w=420 h=24>Throughput Monitor · Peak: {{peak}}%</label>
  <canvas id="chart" x=16 y=68 w=488 h=200 />
  <button x=16 y=280 w=140 h=30 onclick="sampleAndDraw()">Refresh Now</button>
  <button x=168 y=280 w=140 h=30 onclick="togglePause()" id="pauseBtn">Pause</button>
  <timer ms=800 ontick="onTimer()" />
</window>

<script>
  state peak: int = 72;
  let paused: bool = false;
  let bars: int[] = [35, 58, 72, 49, 64, 81, 53, 68];

  function onTimer() {
    if (!paused) {
      sampleAndDraw();
    }
  }

  function togglePause() {
    paused = !paused;
    if (paused) { pauseBtn.text = "Resume"; } else { pauseBtn.text = "Pause"; }
  }

  function sampleAndDraw() {
    let maxVal: int = 0;
    for (let i: int = 0; i < bars.length; i++) {
      let next: int = 15 + Math.random(80);
      bars[i] = next;
      if (next > maxVal) { maxVal = next; }
    }
    peak = maxVal;
    renderChart();
  }

  function renderChart() {
    chart.clear(0x111827);
    chart.drawRect(0, 0, 487, 199, 0x374151);

    for (let i: int = 0; i < bars.length; i++) {
      let h: int = (bars[i] * 150) / 100;
      let x: int = 24 + i * 56;
      let y: int = 172 - h;
      let color: int = 0x2563EB;
      if (bars[i] >= 75) { color = 0x0F766E; }
      chart.fillRect(x, y, 36, h, color);
      chart.drawText(x + 6, y - 18, String(bars[i]), 0xE5E7EB);
    }
  }
</script>`,
  },
  {
    id: 'ex-tray-daemon',
    category: 'Background & Admin',
    title: 'Silent System-Tray Health Monitor Daemon',
    summary:
      'Runs invisibly in the Windows system tray with a single-instance mutex, checks an HTTP health endpoint on an interval, logs results, and sends Windows toast alerts on failure.',
    filename: 'health-daemon.waml',
    compileCmd: 'waml health-daemon.waml -o HealthMonitor.exe --icon app.ico --app "Health Monitor"',
    highlights: ['Zero console window', 'daemon.singleInstance mutex', 'Tray icon + toast notifications', 'Append-only daemon.log'],
    code: `<daemon name="HealthMonitor"
        tray="Health Monitor — Watching API"
        interval=30000
        onstart="onStart()"
        ontick="checkHealth()"
        onstop="onStop()">
  <menu>
    <item title="Check Now" onclick="checkHealth()" />
    <hr />
    <item title="Exit" onclick="daemon.stop()" />
  </menu>
</daemon>

<script>
  let checks: int = 0;

  function onStart() {
    if (!daemon.singleInstance("Local\\WamlHealthMonitorMutex")) {
      daemon.stop();
      return;
    }
    daemon.log("health.log", "HealthMonitor started");
    checkHealth();
  }

  function checkHealth() {
    checks = checks + 1;
    let body: string = http.get("https://httpbin.org/status/200");
    let code: int = http.status();

    if (code == 200) {
      daemon.log("health.log", "check #" + String(checks) + " OK (" + String(body.length) + " B)");
    } else {
      daemon.log("health.log", "check #" + String(checks) + " FAILED status=" + String(code));
      daemon.notify("Health Alert", "Endpoint returned HTTP " + String(code));
    }
  }

  function onStop() {
    daemon.log("health.log", "HealthMonitor stopped cleanly");
  }
</script>`,
  },
  {
    id: 'ex-uac-tool',
    category: 'Background & Admin',
    title: 'Least-Privilege UAC Service Installer with C FFI',
    summary:
      'Starts cleanly as a standard user (no startup UAC popup), displays a native UAC shield button, elevates only when clicked, and calls Windows DLL APIs directly via extern.',
    filename: 'service-admin.waml',
    compileCmd: 'waml service-admin.waml -o ServiceAdmin.exe --app "Service Admin"',
    highlights: ['Default standard-user startup', 'Native <button shield> badge', 'On-demand uac.elevate()', 'Typed extern DLL call'],
    code: `<window title="Service Admin" width=400 height=200 onload="refreshStatus()">
  <label id="modeLbl">Checking privilege level...</label>
  <label id="uptimeLbl">System uptime: —</label>
  <row>
    <button shield onclick="installService()">Install Service</button>
    <button shield onclick="removeService()">Uninstall</button>
  </row>
  <button onclick="refreshStatus()">Refresh Uptime</button>
</window>

<script>
  extern "kernel32.dll" function GetTickCount64(): int;

  function refreshStatus() {
    let mins: int = GetTickCount64() / 60000;
    uptimeLbl.text = "System uptime: " + String(mins) + " minute(s)";
    if (uac.isElevated()) {
      modeLbl.text = "Mode: Administrator (elevated)";
    } else {
      modeLbl.text = "Mode: Standard user (click a shield button to elevate)";
    }
  }

  function installService() {
    if (!uac.isElevated()) {
      uac.elevate("--install");
      return;
    }
    daemon.install("WamlHealthSvc", "Waml Health Service");
    info("Windows service installed.", "Service Admin");
  }

  function removeService() {
    if (!uac.isElevated()) {
      uac.elevate("--uninstall");
      return;
    }
    daemon.uninstall("WamlHealthSvc");
    info("Windows service removed.", "Service Admin");
  }
</script>`,
  },
];
