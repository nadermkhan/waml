# Standard Library, SQLite3, Networking, System APIs, C FFI, Daemons, and UAC

Every standard library subsystem in Waml is tree-shaken at compile time (`rt_used[RT_MAX]` in `src/runtime.inc`). Programs that do not call `http.*`, `json.*`, `db.*`, `env.*`, `fs.*`, `clipboard.*`, `process.*`, `daemon.*`, or `uac.*` pay zero binary size cost for them.

---

## 1. String Standard Library (`src/str_runtime.inc`)

All string methods return UTF-8 strings (allocated from the current thread's Hanson arena or heap-duplicated on assignment) and operate safely on arbitrary lengths:

| Method | Return | Description |
|---|---|---|
| `s.trim()` | `string` | Strips leading and trailing ASCII whitespace (`' '`, `\t`, `\r`, `\n`) |
| `s.toLowerCase()` / `s.toLower()` | `string` | Converts ASCII `A-Z` to lowercase |
| `s.toUpperCase()` / `s.toUpper()` | `string` | Converts ASCII `a-z` to uppercase |
| `s.contains(sub)` | `bool` | `true` if `sub` appears anywhere in `s` |
| `s.startsWith(prefix)` | `bool` | `true` if `s` starts with `prefix` |
| `s.endsWith(suffix)` | `bool` | `true` if `s` ends with `suffix` |
| `s.indexOf(sub)` | `int` | 0-based byte index of first match, or `-1` |
| `s.slice(start[, end])` | `string` | Substring from `start` to `end` (supports negative indices) |
| `s.replace(old, new)` | `string` | Replaces all occurrences of `old` with `new` |
| `s.split(sep)` | `string[]` | Splits `s` into a typed `string[]` array (`parts[0].toUpperCase()` works directly) |

```js
let raw: string = "  alpha,beta,gamma  ";
let parts: string[] = raw.trim().split(",");
for (let p of parts) {
    console.log(p.toUpperCase());
}
```

---

## 2. RFC 8259 JSON (`src/json_runtime.inc`)

Waml includes a native recursive-descent JSON parser and serializer with strict RFC 8259 validation (escaped control characters, `\uXXXX` escapes, UTF-8 handling, nesting depth limit, and trailing-token rejection):

| Function | Return | Description |
|---|---|---|
| `json.parse(str)` | `map` | Parses a JSON object into a type-tagged `map` |
| `json.parseArray(str)` | `array` | Parses a JSON array into a type-tagged `array` |
| `json.stringify(val)` | `string` | Serializes `map`, `array`, nested structures, floats (tag `8`), and `db.findAll()` rows to JSON |
| `json.ok()` | `bool` | `true` if the most recent parse succeeded |
| `json.has(obj, key)` | `bool` | `true` if `key` exists in `obj` |
| `json.getStr(obj, key)` | `string` | Reads string property (returns `""` if missing) |
| `json.getInt(obj, key)` | `int` | Reads integer property |
| `json.getFloat(obj, key)` | `float` | Reads SSE2 binary64 float property (widens integer values automatically) |
| `json.getBool(obj, key)` | `bool` | Reads boolean property |
| `json.getObj(obj, key)` | `map` | Reads nested object property |
| `json.getArray(obj, key)` | `array` | Reads nested array property |

```js
let doc: map = json.parse("{\"host\":\"api.local\",\"port\":8080,\"ratio\":0.75,\"ok\":true}");
if (json.ok()) {
    let host: string = json.getStr(doc, "host");
    let ratio: float = json.getFloat(doc, "ratio");
    console.log(host + " -> " + json.stringify(doc));
}
```

See [examples/str_json_test.waml](../examples/str_json_test.waml).

---

## 3. Native HTTPS and HTTP Client (`src/http_runtime.inc`)

`http.*` loads Windows `winhttp.dll` on demand via `LoadLibraryA` + `GetProcAddress`. TLS (`https://`) enables `WINHTTP_FLAG_SECURE` automatically and reads response bodies into dynamically growing heap buffers.

| Function | Return | Description |
|---|---|---|
| `http.get(url)` | `string` | Sends an HTTP/HTTPS `GET` request and returns the response body |
| `http.post(url, body[, contentType])` | `string` | Sends a `POST` request (defaults to `application/json`) |
| `http.request(method, url, body, contentType)` | `string` | Sends an arbitrary HTTP method (`PUT`, `PATCH`, `DELETE`, etc.) |
| `http.setHeader(name, value)` | `void` | Adds a custom request header (up to 16 active headers) |
| `http.clearHeaders()` | `void` | Clears all custom request headers |
| `http.status()` | `int` | HTTP status code of the last response (for example, `200`, `404`), or `0` on transport failure |
| `http.error()` | `string` | Win32 error description if the last request failed |

```js
http.setHeader("Accept", "application/json");
let body: string = http.get("https://httpbin.org/get");
if (http.status() == 200) {
    let res: map = json.parse(body);
    console.log(json.getStr(res, "url"));
}
http.clearHeaders();
```

See [examples/http_test.waml](../examples/http_test.waml).

---

## 4. Embedded SQLite3 Database (`src/db_runtime.inc`)

`db.*` binds Windows' built-in `winsqlite3.dll` (SQLite 3.x) with WAL journaling, foreign key enforcement (`PRAGMA foreign_keys = ON`), `PRAGMA user_version` schema migrations, ACID transactions, prepared statements, and Room-style helpers.

### Connection, Schema, and CRUD

| Function | Description |
|---|---|
| `db.open(path)` | Opens a SQLite database file (or `":memory:"`); enables WAL mode and foreign keys |
| `db.close()` | Closes the active database connection |
| `db.table(name, schema)` | Runs `CREATE TABLE IF NOT EXISTS name (schema)` |
| `db.insert(table, rowMap)` | Generates a parameterized `INSERT` statement and binds every map value by its runtime type tag (`int` -> `sqlite3_bind_int64`, `string` -> `sqlite3_bind_text`, `float` -> `sqlite3_bind_double`, `null` -> `sqlite3_bind_null`) |
| `db.findAll(table)` | Returns an `array` of `map` rows from `SELECT * FROM table` |
| `db.findById(table, id)` | Returns a single `map` row matching `id` |
| `db.getText(row, col)` / `db.getInt(row, col)` | Typed field readers for rows returned by `db.findAll` / `db.findById` / `db.query` |
| `db.deleteById(table, id)` | Parameterized `DELETE FROM table WHERE id = ?` |
| `db.count(table)` | Returns integer row count |
| `db.version()` / `db.setVersion(v)` | Reads or writes `PRAGMA user_version` for schema migrations |

### Transactions, Prepared Statements, and Raw SQL

| Function | Description |
|---|---|
| `db.begin()`, `db.commit()`, `db.rollback()` | Explicit ACID transaction boundaries |
| `db.prepare(sql)` | Compiles a parameterized SQL statement and returns a statement handle |
| `db.bindInt(stmt, idx, val)` | Binds 64-bit integer at 1-based parameter `idx` |
| `db.bindText(stmt, idx, str)` | Binds UTF-8 string at 1-based parameter `idx` |
| `db.bindNull(stmt, idx)` | Binds SQL `NULL` |
| `db.step(stmt)` | Steps the prepared statement (`SQLITE_ROW = 100`, `SQLITE_DONE = 101`) |
| `db.colInt(stmt, col)`, `db.colText(stmt, col)`, `db.colCount(stmt)` | Reads columns from the current row |
| `db.finalize(stmt)` | Destroys the prepared statement handle (pairs cleanly with `defer db.finalize(stmt);`) |
| `db.exec(sql)`, `db.query(sql)`, `db.queryInt(sql)`, `db.queryText(sql)` | Direct SQL execution helpers |
| `db.lastId()`, `db.changes()`, `db.error()` | Last inserted rowid, affected row count, and SQLite error string |

```js
db.open("tasks.db");
defer db.close();

db.table("tasks", "id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL, priority INTEGER");

let row: map = {};
row.set("title", "Verify PE checksum");
row.set("priority", 2);
db.insert("tasks", row);

let rows: array = db.findAll("tasks");
console.log(json.stringify(rows));
```

See [examples/room_tasks.waml](../examples/room_tasks.waml) and [examples/db_test.waml](../examples/db_test.waml).

---

## 5. OS Essentials (`src/os_runtime.inc`)

| Namespace | Functions | Notes |
|---|---|---|
| `env` | `env.args()`, `env.get(name)` | `env.args()` wraps `CommandLineToArgvW` and returns `string[]`; `env.get` wraps `GetEnvironmentVariableW` |
| `fs` | `fs.exists(p)`, `fs.isDir(p)`, `fs.mkdir(p)`, `fs.remove(p)`, `fs.listDir(p)`, `fs.read(p)`, `fs.write(p, s)` | Full Unicode `*W` Win32 APIs; `fs.listDir(p)` returns `string[]` via `FindFirstFileW`/`FindNextFileW`; dynamic buffer sizing for files of any size |
| `clipboard` | `clipboard.set(s)`, `clipboard.get()` | Reads/writes UTF-16LE `CF_UNICODETEXT` on the system clipboard |
| `process` | `process.run(cmd)`, `process.exitCode()` | Spawns a hidden `CreateProcessW` child with inherited pipe handles and captures combined stdout + stderr |

Legacy top-level shortcuts (`readFile(path)`, `writeFile(path, text)`, `openUrl(url)`, `openPath(path)`, `beep()`) remain available alongside `fs.*`.

See [examples/os_tls_test.waml](../examples/os_tls_test.waml).

---

## 5b. Pre-Wrapped Builtin Modules (`src/stdlib_ext_runtime.inc`) and `std/*.waml`

Grounded in Furr & Foster (PLDI 2005 / TOPLAS 2008), Stylos & Myers (FSE 2008 / CACM 2016), Green & Smith (IEEE S&P 2016), and Parnas (CACM 1972), Waml ships a two-layer library so developers rarely need raw `extern`:

### Layer 1 — Tree-Shaken Builtin Namespaces (0 bytes when unused)

| Namespace | Functions | Native Backing |
|---|---|---|
| `crypto` | `crypto.sha256(s)`, `crypto.hmacSha256(key, data)`, `crypto.randomHex(bytes)`, `crypto.protect(s)`, `crypto.unprotect(hex)` | Windows CNG `bcrypt.dll` + DPAPI `crypt32.dll` |
| `reg` | `reg.getStr(k, v)`, `reg.setStr(k, v, s)`, `reg.getInt(k, v)`, `reg.setInt(k, v, n)`, `reg.del(k, v)` | `advapi32.dll` Unicode `*W` (`HKCU\`, `HKLM\`, `HKCR\`, `HKU\`) |
| `sys` | `sys.cpuCount()`, `sys.ramTotalMB()`, `sys.ramFreeMB()`, `sys.screenWidth()`, `sys.screenHeight()`, `sys.uptimeMs()`, `sys.userName()`, `sys.computerName()`, `sys.knownFolder(name)` | `kernel32.dll` + `advapi32.dll` + `shell32.dll` (`desktop`, `documents`, `downloads`, `appdata`, `localappdata`, `temp`, `profile`, `programdata`) |
| `time` | `time.unix()`, `time.nowMs()`, `time.iso()`, `time.year()`, `time.month()`, `time.day()`, `time.hour()`, `time.minute()`, `time.second()`, `time.sleep(ms)` | `GetSystemTimeAsFileTime`, `GetLocalTime`, `Sleep` |
| `path` | `path.join(a, b)`, `path.dir(p)`, `path.base(p)`, `path.ext(p)` | Pure x86-64 UTF-8 path normalization |

### Layer 2 — Embedded `std.*` Modules & ES6+ Named/Namespace Imports (Zero External Header Files!)

All `std/*.waml` library modules are embedded directly inside `waml.exe` at build time (Parnas 1972 modularity in source, single-binary distribution for users — zero external `std/` folder required!). You can import any Layer 1 or Layer 2 module using standard ES6 syntax (bare `std.<name>` or quoted `"std/<name>"`), with optional `as` aliasing and compile-time duplicate-name (`E0311`) & typo (`E0305`) checking:

```js
import { sha256, hmacSha256 as hmac, randomHex } from std.crypto;
import { pid, monitorCount } from std.win32;
import { stop as stopAudio } from std.audio;
import * as net from std.net;

let h: string = sha256("hello");
let host: string = net.extractHost("https://waml.dev/docs");
```

| Module | Exports |
|---|---|
| `std.win32` | `pid()`, `foregroundWindow()`, `focusWindow(hwnd)`, `flashWindow(hwnd)`, `lockWorkstation()`, `isKeyDown(vk)`, `showCursor(visible)`, `findWindowByTitle(title)`, `setAlwaysOnTop(hwnd, enabled)`, `monitorCount()` |
| `std.audio` | `playWav(path)`, `playWavAsync(path)`, `stop()`, `tone(freqHz, durationMs)`, `okSound()`, `warnSound()`, `errorSound()` |
| `std.power` | `keepAwake(keepDisplayOn)`, `allowSleep()`, `pokeDisplay()` |
| `std.net` | `urlEncode(s)`, `urlDecode(s)`, `queryParam(key, val)`, `extractHost(url)` |

Built-in namespaces (`std.crypto`, `std.reg`, `std.sys`, `std.time`, `std.path`, `std.fs`, `std.env`, `std.clipboard`, `std.process`, `std.http`, `std.json`, `std.db`, `std.task`, `std.arena`, `std.uac`, `std.daemon`, `std.math`) work both directly (`crypto.sha256(...)`) and via ES6 imports (`import { sha256 } from std.crypto;` / `import * as c from std.crypto;`).

See [examples/stdlib_ext_test.waml](../examples/stdlib_ext_test.waml) and [examples/es6_import_test.waml](../examples/es6_import_test.waml).

---

## 6. Native Windows Dialogs (`src/runtime.inc`)

| Function | Return | Win32 API |
|---|---|---|
| `alert(msg[, title])` / `info(msg[, title])` | `void` | `MessageBoxW` (`MB_ICONINFORMATION`) |
| `warn(msg[, title])` / `error(msg[, title])` | `void` | `MessageBoxW` (`MB_ICONWARNING` / `MB_ICONERROR`) |
| `confirm(msg[, title])` | `bool` | `MessageBoxW` (`MB_YESNO`, returns `true` on Yes) |
| `confirmCancel(msg[, title])` | `int` | `MessageBoxW` (`MB_YESNOCANCEL`: `1`=Yes, `0`=No, `-1`=Cancel) |
| `retryCancel(msg[, title])` | `bool` | `MessageBoxW` (`MB_RETRYCANCEL`) |
| `msgBox(msg, title, flags)` | `int` | Raw `MessageBoxW` |
| `prompt(msg[, title[, defaultText]])` | `string` | Modal Win32 input dialog |
| `openFile([filter[, title]])` / `saveFile([filter[, title]])` | `string` | `GetOpenFileNameW` / `GetSaveFileNameW` |
| `pickFolder([title])` | `string` | `SHBrowseForFolderW` + `SHGetPathFromIDListW` |
| `pickColor([initialRgb])` | `int` | `ChooseColorW` (returns `0x00BBGGRR` COLORREF or `-1`) |
| `pickFont()` | `string` | `ChooseFontW` (returns font family name) |
| `printDialog()` | `bool` | `PrintDlgW` |
| `aboutDialog(appName, extraText)` | `void` | `ShellAboutW` |

---

## 7. C Foreign Function Interface (FFI)

Waml supports both compile-time typed `extern` declarations and runtime dynamic `ffi.*` loading using the standard Windows x64 ABI (`rcx`, `rdx`, `r8`, `r9`, stack args 5..8, 32-byte shadow space).

### Declarative `extern` (Recommended)

```js
extern "kernel32.dll" function GetTickCount64(): int;
extern "user32.dll" function MessageBeep(uType: int): int;
extern "kernel32.dll" function GetCurrentPid(): int as "GetCurrentProcessId";

let upMs: int = GetTickCount64();
let pid: int = GetCurrentPid();
```

`extern` supports up to 8 arguments, automatic `LoadLibraryA` + `GetProcAddress` trampoline emission, and compile-time argument count/type checking.

### Dynamic `ffi.*`

```js
let lib: ptr = ffi.open("kernel32.dll");
defer ffi.close(lib);
let fnPtr: ptr = ffi.sym(lib, "GetCurrentProcessId");
let pid: int = ffi.call(fnPtr);
```

`ffi.cstr(str)` returns the raw null-terminated UTF-8 pointer for passing C strings to `ffi.call`.

See [examples/ffi_test.waml](../examples/ffi_test.waml).

---

## 8. Background Daemons and Windows SCM Services

Waml emits headless GUI-subsystem executables (zero console window flash) for both user-session daemons and Windows Service Control Manager (SCM) services:

```html
<daemon name="SyncAgent"
        tray="SyncAgent Running"
        interval=5000
        onstart="onStart()"
        ontick="onTick()"
        onstop="onStop()">
  <menu>
    <item title="Sync Now" onclick="onTick()" />
    <item title="Exit" onclick="daemon.stop()" />
  </menu>
</daemon>
```

### Daemon and Service APIs

| Function | Description |
|---|---|
| `daemon.singleInstance(mutexName)` | Creates a named Windows mutex (`CreateMutexA`); returns `false` if another instance already holds it |
| `daemon.tray(tooltip)` / `daemon.removeTray()` | Registers or removes a `Shell_NotifyIconA` notification area icon |
| `daemon.notify(title, message)` | Displays a Windows tray balloon/toast notification |
| `daemon.log(path, line)` | Appends timestamped UTF-8 lines using `FILE_APPEND_DATA` (atomic append, safe across restarts) |
| `daemon.sleep(ms)` | Interruptible sleep that yields cleanly if `daemon.stop()` or an SCM stop arrives |
| `daemon.stop()` / `daemon.running()` | Signals clean loop termination and queries active run state |
| `daemon.isService()` | `true` when started by the Windows Service Control Manager (`StartServiceCtrlDispatcherA`) |
| `daemon.install(name, displayName)` / `daemon.uninstall(name)` | Registers or removes the executable as a Windows service (`CreateServiceA` / `DeleteService`, requires admin privileges) |

Between ticks, the daemon loop automatically calls `arena.reset()` so long-running background services keep constant memory usage. When compiled as `<service>`, running the executable directly from a terminal falls back to standalone foreground mode if SCM is not the parent process.

See [examples/daemon_lifecycle_test.waml](../examples/daemon_lifecycle_test.waml), [examples/daemon_demo.waml](../examples/daemon_demo.waml), and [examples/service_demo.waml](../examples/service_demo.waml).

---

## 9. Least-Privilege UAC Elevation

Following Saltzer and Schroeder (1975) and Motiee et al. (2010), every Waml executable defaults to `<requestedExecutionLevel level="asInvoker" uiAccess="false"/>`. Setting `--uac admin` or `uac="admin"` triggers compile-time warning `W0110` so developers prefer on-demand elevation for administrative actions:

```html
<window title="System Tool" width=360 height=140>
  <label id="status">Standard user mode</label>
  <button shield onclick="runAdminTask()">Install Service</button>
</window>

<script>
  function runAdminTask() {
    if (!uac.isElevated()) {
      uac.elevate("--install-now");
      return;
    }
    daemon.install("MySvc", "My Waml Service");
    status.text = "Installed.";
  }
</script>
```

| Feature / Function | Description |
|---|---|
| `<button shield>` | Calls `SendMessageW(hwnd, BCM_SETSHIELD, 0, 1)` to draw the native Windows UAC shield badge |
| `uac.isElevated()` | Queries the process token (`OpenProcessToken` + `GetTokenInformation(TokenElevation)`) |
| `uac.elevate([args])` | Relaunches the current executable with `"runas"` via `ShellExecuteW` |
| `uac.runAs(exePath[, args])` | Launches another executable with `"runas"` elevation |

See [examples/uac_manager.waml](../examples/uac_manager.waml).
