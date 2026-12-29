# Waml

Waml (v3.0) is a compiled Windows programming language that uses HTML-inspired tags for native Win32 controls and JavaScript/TypeScript-style logic in `.waml` files. Its compiler (`waml.exe`, 189,952 bytes) is written in FASM x86-64 assembly and emits standalone 22,528–43,520 byte Windows x86-64 PE64 executables, console tools, background daemons, and Windows SCM services. It does not bundle Electron, WebView2, a CSS engine, or runtime DLLs.

- Documentation: https://nadermkhan.github.io/waml/
- Source and issues: https://github.com/nadermkhan/waml
- Author: Nader Mahbub Khan

---

## Key specifications

| Metric | Value |
|---|---|
| Compiler binary (`waml.exe`) | `189,952 bytes` (~185.5 KB, FASM x86-64) |
| Emitted PE64 binary size | `22,528 – 43,520 bytes` across 26 built-in examples |
| UI stack | Native Win32 + Common Controls v6 (`ICC_*` `0xFFFF`) |
| Encoding | UTF-16LE (`*W`) Win32 GUI + UTF-8 console (`65001`) + dynamic `HeapAlloc` buffers |
| DPI scaling | Per-Monitor DPI Awareness v2 + live `WM_DPICHANGED` rescaling |
| PE64 hardening | `DYNAMIC_BASE`, `HIGH_ENTROPY_VA`, `NX_COMPAT`, read-only `.rdata`, `.reloc`, PE32+ CheckSum |
| Runtime safety | Vectored Exception Handler (`AddVectoredExceptionHandler`) crash reporter |
| Static analysis | 27 error codes (`E0101`–`E0402`), 9 warning codes (`W0101`–`W0110`), Levenshtein typo suggestions |
| Embedded database | Built-in `winsqlite3.dll` (SQLite 3.x, WAL mode, foreign keys, `PRAGMA user_version`) |
| External dependencies | FASM to assemble `waml.exe`; none at runtime |

---

## Quick start

### 1. Write a `.waml` file (`examples/hello.waml`)

```html
<window title="Hello waml" width=380 height=150>
  <label id="info" x=20 y=22 w=340 h=24>Welcome to waml — HTML & JS compiled to native Win32!</label>
  <button x=20 y=64 w=150 h=34 onclick="sayHi()">Say Hello</button>
  <button x=190 y=64 w=150 h=34 onclick="close()">Quit</button>
</window>

<script>
  function sayHi() {
    alert("Hello from native x86-64 Win32!", "waml");
    info.text = "Clicked! Common Controls v6 + DPI v2 active.";
  }
</script>
```

### 2. Build the compiler and run all checks

```powershell
# Assembles waml.exe, compiles all 26 examples (--Werror), and runs ASM, CLI, GUI, HTTP, and compiler checks
powershell -ExecutionPolicy Bypass -File build.ps1

# Or pass a custom FASM path (also reads FASM_EXE, FASM_DIR, or PATH)
.\build.ps1 -FasmPath C:\fasm\FASM.EXE
```

### 3. Compile any `.waml` file into a PE64 executable

```powershell
.\waml.exe examples\showcase.waml -o build\showcase.exe
.\build\showcase.exe
```

---

## CLI options

```text
waml.exe [options] <source.waml> [-o <output.exe>]
```

Unrecognized `-` / `--` flags and extra positional arguments exit with an error instead of becoming output filenames.

| Flag | Purpose |
|---|---|
| `-o <file>` | Output PE64 executable path (defaults to replacing `.waml` with `.exe`) |
| `--cli` | Emit Console subsystem executable (default: GUI) |
| `--icon <file.ico>` | Embed custom Windows `.ico` (`RT_ICON` + `RT_GROUP_ICON` + window icon) |
| `--app <name>` | Set PE `ProductName`, `InternalName`, and Manifest identity name |
| `--ver <a.b.c.d>` | Set PE `FileVersion`, `ProductVersion`, and `VS_FIXEDFILEINFO` |
| `--author <name>` | Set PE `CompanyName` and `LegalCopyright` (defaults to empty) |
| `--desc <text>` | Set PE `FileDescription` and Manifest `<description>` |
| `--uac <level>` | UAC manifest level: `asInvoker` (default), `highest`, or `admin` |
| `--daemon` | Emit headless background daemon (GUI subsystem, no console window) |
| `--check`, `-c` | Run compile-time type, null, and safety analysis without emitting a binary |
| `--debug`, `-d` | Dump control tree, symbol table, function table, and PE64 section map |
| `--Werror` | Promote all warnings to errors and abort without writing `.exe` |
| `--no-warn` | Suppress warnings (errors are still reported) |
| `--color` / `--no-color` | Force ANSI color output on or off |
| `--about`, `--version`, `-v` | Print compiler version, feature summary, and author credits |

---

## Language overview

### Auto-layout UI and 24 native Win32 controls

Coordinates (`x`, `y`, `w`/`width`, `h`/`height`) are optional. Omit them to stack controls with `<row>`, `<col>`, `<div>`, `<section>`, `<form>`, `<main>`, `<header>`, `<footer>`, and `<br />`, or mix in explicit 96-DPI pixel coordinates where you want exact placement. Windows default to non-resizable; opt in with `resizable="true"`, and add `anchor="fill"` / `anchor="bottom,right"` / `flex="1"` on child controls for flicker-free atomic `DeferWindowPos` reflow on `WM_SIZE`.

- Roots and chrome: `<window>`, `<daemon>`, `<service>`, `<menu>`, `<item>`, `<timer>`
- Standard controls: `<label>` (`<p>`, `<span>`), `<button>` (`<btn>`, optional `shield` flag for UAC), `<input>`, `<password>`, `<textarea>` (`<memo>`), `<checkbox>`, `<radio>`, `<group>` (`<fieldset>`), `<hr>`, `<select>` (`<dropdown>`), `<listbox>` (`<list>`), `<scrollbar>`
- Common Controls v6: `<progress>`, `<slider>` (`<range>`), `<statusbar>`, `<tabs>`, `<spinner>`, `<datepicker>`, `<calendar>`, `<tree>`, `<table>` (`<listview>`), `<a>` (`<link>`), `<ip>`, `<hotkey>`
- Tooltips and options: `tip="..."` on any control; `<option>` children inside `<select>`, `<listbox>`, `<tabs>`, `<tree>`, and `<table>`

### Window and daemon lifecycle hooks and events

Declare lifecycle and desktop event handlers directly on `<window>`, `<daemon>`, and `<service>`. Apps that omit a hook emit zero dispatch code for it (`build/hello.exe` stays `22,528 bytes`).

```html
<window title="Editor" width=640 height=480 resizable="true"
        onload="init()"
        onresize="relayout()"
        onkeydown="onKey()"
        onfocus="setActive(true)"
        onblur="setActive(false)"
        ondrop="openDropped()"
        onclose="if (dirty) event.preventDefault();"
        onunload="cleanup()">
  <label id="status" x=16 y=16 w=600 h=24>Ready</label>
</window>
```

- Window lifecycle: `onload` (after control init), vetoable `onclose` (`WM_CLOSE`; veto with `event.preventDefault()`, `return false;`, or a `false` boolean return), and `onunload` (`WM_DESTROY`, runs after killing all active `<timer>` handles via `KillTimer`).
- Desktop events: `onresize` (`event.width`, `event.height`), `onkeydown` (`event.key`, `event.ctrl`, `event.shift`, `event.alt`), `onfocus` (`WM_SETFOCUS`), and `onblur` (`WM_KILLFOCUS`).
- Control events and menu shortcuts: `oninput` (`EN_CHANGE`) on `<input>`/`<password>`/`<textarea>`, `ondblclick` (`LBN_DBLCLK` / `NM_DBLCLK`) on `<listbox>`/`<table>`/`<tree>`, and `<item title="Save" shortcut="Ctrl+S" onclick="save()" />` compiled to a native Win32 accelerator table (`CreateAcceleratorTableW` / `TranslateAcceleratorW`).
- File drag-and-drop: `ondrop` (`WM_DROPFILES`; calls `DragAcceptFiles` only when declared, extracts the dropped UTF-16LE path via `DragQueryFileW`, exposes UTF-8 `event.file`, and releases with `DragFinish`).
- Daemon and service lifecycle: `<daemon onstart="..." ontick="..." onstop="...">` and `<service onstart="..." ontick="..." onstop="...">` run `onstart` before the tick loop and `onstop` after loop exit / SCM stop, before tray cleanup.
- See [examples/lifecycle_test.waml](examples/lifecycle_test.waml), [examples/daemon_lifecycle_test.waml](examples/daemon_lifecycle_test.waml), [examples/events_accel_test.waml](examples/events_accel_test.waml), and [tests/unit_lifecycle_test.asm](tests/unit_lifecycle_test.asm).

### Static types, null safety, collections, modules, and memory

```js
import "math_mod.waml" as math;

let count: int = math.square(12);
let nick: string? = null;
let display: string = nick ?? "Guest";

let nums: array = [10, 20, 30];
nums.push(40);

let scores: map = {};
scores.set("alice", 100);

let p: ptr = mem.alloc(64);
mem.write64(p, 0, 42);
mem.free(p);
```

- Assigning `null` to a non-nullable binding fails at compile time (`E0315`).
- Using a nullable `T?` value without `??` or a null guard fails at compile time (`E0316`).
- Maps use an O(1) open-addressed FNV-1a hash table (`src/map_runtime.inc`) with tombstone deletion, type-tagged values, heap-copied keys and string values, and 2x resizing at 70% load.
- Namespaced imports (`import "mod.waml" as ns;`) check types and argument counts at compile time, deduplicate cycles, resolve relative paths (`E0401`), and report errors against the module's own filename and line number.
- Overwritten string variables and map string entries free their previous heap allocation.
- Perceus-style scope-exit drops free non-escaping local `string` variables automatically on function return (preserving returned local strings through the Hanson arena), and `mem.freeArr(a)` / `mem.freeMap(m)` / `mem.liveStrings()` support explicit collection cleanup and leak checks.
- Transient string transforms and `json.stringify()` allocate from a Hanson 64 KB bump-pointer arena (`arena.reset()`, `arena.used()`, `arena.slabs()`, `arena.resets()`) that resets automatically after every daemon tick.
- Background workers (`task.run(workFn, doneFn)`, `task.spawn(workFn)`, `task.join(h)`, `task.joinStr(h)`, `task.active()`, `task.sleep(ms)`) run blocking work on native Win32 threads and marshal GUI callbacks back onto the UI thread via `PostMessageW(WM_APP + 1)`. See [examples/task_layout_test.waml](examples/task_layout_test.waml) and [examples/arena_mem_test.waml](examples/arena_mem_test.waml).

### Embedded SQLite3 (`db.*`), HTTPS (`http.*`), JSON (`json.*`), string stdlib, dialogs, C FFI, daemons, and UAC

- String standard library (tree-shaken in `src/str_runtime.inc`): `.trim()`, `.toLowerCase()`/`.toLower()`, `.toUpperCase()`/`.toUpper()`, `.contains(s)`, `.startsWith(s)`, `.endsWith(s)`, `.indexOf(s)`, `.slice(start[, end])`, `.replace(old, new)`, `.split(sep)`, plus `arr.getStr(i)` for typed string indexing.
- Native RFC 8259 JSON (tree-shaken in `src/json_runtime.inc`): `json.parse(str)`, `json.parseArray(str)`, `json.stringify(val)` (handles nested maps, tagged mixed-type arrays, string escaping, and `db.findAll()` rows directly), `json.ok()`, `json.getStr`, `json.getInt`, `json.getBool`, `json.getObj`, `json.getArray`, and `json.has`. See [examples/str_json_test.waml](examples/str_json_test.waml).
- Native HTTPS/HTTP client (`http.*` via Windows `winhttp.dll`, tree-shaken in `src/http_runtime.inc`): `http.get(url)`, `http.post(url, body[, contentType])`, `http.request(method, url, body, contentType)`, `http.setHeader(name, value)`, `http.clearHeaders()`, `http.status()`, and `http.error()` with automatic TLS (`WINHTTP_FLAG_SECURE`) and dynamic response buffers. See [examples/http_test.waml](examples/http_test.waml).
- Room-style database (`db.*` via Windows `winsqlite3.dll`): `db.open(path)` (supports `":memory:"`), `db.close()`, `db.table(name, schema)`, `db.insert(table, rowMap)` (binds integers and strings by map value tag to prevent SQL injection), `db.findAll(table)`, `db.findById(table, id)`, `db.getText(row, col)`, `db.getInt(row, col)`, `db.deleteById(table, id)`, `db.count(table)`, `db.version()` / `db.setVersion(v)` (`PRAGMA user_version`), transactions (`db.begin`, `db.commit`, `db.rollback`), prepared statements (`db.prepare`, `db.bindInt`, `db.bindText`, `db.bindNull`, `db.step`, `db.colInt`, `db.colText`, `db.colCount`, `db.finalize`), raw queries (`db.exec`, `db.query`, `db.queryInt`, `db.queryText`), `db.lastId()`, `db.changes()`, and `db.error()`. See [examples/room_tasks.waml](examples/room_tasks.waml) and [examples/db_test.waml](examples/db_test.waml).
- Native dialogs: `alert`, `info`, `warn`, `error`, `confirm`, `confirmCancel`, `retryCancel`, `msgBox`, modal `prompt`, `openFile`, `saveFile`, `pickFolder`, `pickColor`, `pickFont`, `printDialog`, and `aboutDialog`.
- C FFI: declarative `extern "dll.dll" function Name(...): RetType [as "CExport"];` trampolines (up to 8 arguments), plus dynamic `ffi.open`, `ffi.sym`, `ffi.call`, `ffi.cstr`, and `ffi.close`.
- Daemons and SCM services: named-mutex `daemon.singleInstance()`, tray icons and notifications (`daemon.tray`, `daemon.notify`), append-only logs (`daemon.log`), SCM registration (`daemon.install`, `daemon.uninstall`), and standalone fallback when not started by the Service Control Manager.
- Least-privilege UAC: default `asInvoker` manifest, compile-time `W0110` warning on static `uac="admin"`, `<button shield>` (`BCM_SETSHIELD`), and on-demand `uac.isElevated()`, `uac.elevate()`, and `uac.runAs()`.

---

## Compile-time diagnostics

The diagnostic engine in [src/diag.inc](src/diag.inc) formats messages with a Toulmin structure, multi-line context, caret spans, ANSI color output, and an x86-64 Levenshtein edit-distance helper for typo suggestions:

```text
error[E0301]: undefined variable or control 'statuz'
   --> app.waml:9:3
    |
  8 |   LIMIT = 200;
  9 |   statuz.text = "Oops";
    |   ^^^^^^ not found in this scope
 10 |   p.innerText = "Bad prop";
    |
    = note: declare variables with let/var/const, or give HTML elements an id="..." attribute.
    = help: did you mean 'status'?
```

- 27 error codes: `E0101`–`E0103` (lexer), `E0201`–`E0206` (HTML), `E0301`–`E0316` (JS, DOM, types, null safety), `E0401`–`E0402` (modules and `.ico` files).
- 9 warning codes: `W0101`–`W0104`, `W0106`–`W0110` (bounds, zero-size controls, unused variables/functions, buttons without `onclick`, unreachable code, shadowing, duplicate `<window>`, static `uac="admin"`).

The searchable diagnostic table lives at https://nadermkhan.github.io/waml/#diagnostics.

---

## Research references

1. Barik et al. (2018), *"How Should Compilers Explain Problems to Developers?"* (ESEC/FSE 2018): Toulmin diagnostic layout.
2. Barik et al. (2017), *"Do Developers Read Compiler Error Messages?"* (ICSE 2017): visual hierarchy and short context windows.
3. Becker et al. (2019), *"Compiler Error Messages Considered Unhelpful"* (ITiCSE-WGR 2019): plain-language phrasing.
4. Traver (2010), *"On Compiler Error Messages: What They Say and What They Mean"* (`10.1155/2010/602570`): symptom-vs-cause citations.
5. Marceau, Fisler, and Krishnamurthi (2011), *"Measuring the Effectiveness of Error Messages Designed for Novice Programmers"* (SIGCSE 2011): construct-aligned caret spans.
6. Levenshtein (1966), *"Binary Codes Capable of Correcting Deletions, Insertions, and Reversals"* (*Soviet Physics Doklady*, 10(8), 707–710): edit-distance typo suggestions in x86-64.
7. Saltzer and Schroeder (1975), *"The Protection of Information in Computer Systems"* (*Proc. IEEE*, 63(9), 1278–1308): least-privilege `asInvoker` default and `W0110`.
8. Motiee, Hawkey, and Beznosov (2010), *"Do Windows Users Follow the Principle of Least Privilege?"* (SOUPS 2010): explicit `<button shield>` elevation cues.
9. Candea et al. (2004), *"Microreboot"* (OSDI 2004), and Stevens and Rago, *APUE*: stateless daemonization, single-instance mutex, `<=50ms` SCM stop polling, and `FILE_APPEND_DATA` logging.
10. McKeeman (1965), *"Peephole Optimization"* (*Communications of the ACM*, 8(7), 443–444): store-then-reload elision/register-forwarding and self-move elimination in `src/codegen.inc`.
11. Debray et al. (2000), *"Compiler Techniques for Code Compaction"* (*ACM TOPLAS*, 22(2), 378–415): per-binary runtime tree-shaking via `rt_used[RT_MAX]` so optional subsystems (`db.*`, `daemon.*`, `uac.*`, dialogs) are emitted only when called.
12. Celis, Larson, and Munro (1985), *"Robin Hood Hashing"* (FOCS 1985): informed replacing the fixed 64-slot linear-scan map with an O(1) open-addressed FNV-1a hash map, tombstones, and 2x resizing at 70% load (`src/map_runtime.inc`).
13. Harel (1987), *"Statecharts: A Visual Formalism for Complex Systems"* (*Science of Computer Programming*, 8(3), 231–274): deterministic exit ordering for `<window onunload="...">` (`KillTimer` for all active timers before running `onunload` and `PostQuitMessage`) and `<daemon>`/`<service>` `onstart` → `ontick` → `onstop` transitions.
14. Myers (1991), *"Separating Application Code from Toolkits: Eliminating the Spaghetti of Callbacks"* (UIST 1991): declarative `<item shortcut="Ctrl+S">` bindings unified with menu commands through native Win32 accelerator tables.
15. Fielding (2000), *Architectural Styles and the Design of Network-based Software Architectures* (UC Irvine), and Langdale & Lemire (2019), *"Parsing Gigabytes of JSON per Second"* (*VLDB Journal*, 28(6), 941–960): stateless WinHTTP client semantics and strict RFC 8259 JSON escape, UTF-8, nesting-depth, and trailing-token validation.
16. Ousterhout (1996), *"Why Threads Are a Bad Idea (for Most Purposes)"* (USENIX ATC 1996), and Agha (1986), *Actors* (MIT Press): native Win32 worker threads (`task.run`/`task.spawn`) isolated from HWND state by marshaling completion callbacks onto the UI thread via `WM_APP + 1`.
17. Badros, Borning, and Stuckey (2001), *"The Cassowary Linear Arithmetic Constraint Solving Algorithm"* (*ACM TOCHI*, 8(4), 267–306): declarative `anchor` / `flex` responsive window reflow via atomic `BeginDeferWindowPos`/`DeferWindowPos`/`EndDeferWindowPos`.
18. Hanson (1990), *"Fast Allocation and Deallocation of Memory Based on Object Lifetimes"* (*SPE*, 20(1), 5–12), and Reinking et al. (2021), *"Perceus: Garbage Free Reference Counting with Reuse"* (PLDI 2021): bump-pointer slab arenas reset per daemon tick and deterministic compile-time scope-exit drops for local strings.

---

## Project layout

```text
waml/
  src/
    waml.asm            # Compiler entry point, CLI flags, file I/O
    defs.inc            # Tokens, control kinds, PE64 & runtime constants
    diag.inc            # Diagnostic renderer, Levenshtein engine, static analyzer, --debug dumper
    html_parser.inc     # HTML UI parser & compile-time validation
    lexer.inc           # JavaScript lexer with exact byte-offset spans
    codegen.inc         # x86-64 machine code, RIP-relative fixups & McKeeman peephole
    runtime.inc         # Win32 runtime (ComCtl v6, DPI v2, dynamic UTF-8/16, dialogs, daemons, UAC, crash handler)
    map_runtime.inc     # O(1) FNV-1a open-addressed hash map with 2x auto-grow & tombstones
    str_runtime.inc     # Debray-compacted string stdlib (trim, case, contains, slice, replace, split)
    json_runtime.inc    # Debray-compacted RFC 8259 JSON parser, serializer & typed getters
    http_runtime.inc    # Debray-compacted winhttp.dll HTTPS/HTTP client with dynamic response buffers
    task_runtime.inc    # Debray-compacted Win32 worker threads & WM_APP+1 UI-thread actor marshaling
    arena_runtime.inc   # Debray-compacted Hanson 64KB slab arena & collection destructors
    json_http_parser.inc # Parser bindings for json.* and http.*
    task_arena_parser.inc # Parser bindings for task.* and arena.*
    db_runtime.inc      # winsqlite3.dll runtime (ACID, WAL, migrations, typed parameterized CRUD)
    db_parser.inc       # Room-style SQLite3 (db.*) parser bindings
    parser.inc          # JS parser, type/null/DOM checks, Perceus drops & Win32 glue
    pe_emit.inc         # Standalone PE64 emitter (.text, .rdata, .data, .rsrc, .reloc)
  examples/             # 27 .waml files (26 apps/tests + math_mod.waml) & waml.ico
  tests/                # Pure FASM x86-64 assembly unit tests (unit_lifecycle_test.asm)
  docs/                 # React + Vite SWC static documentation site (GitHub Pages)
  build.ps1             # Assembles waml.exe, compiles 26 examples (--Werror), runs ASM/CLI/GUI/HTTP/compiler checks
  .github/workflows/    # Windows CI (ci-windows.yml) and GitHub Pages deployment (deploy-docs.yml)
```

---

## Code signing

Waml-emitted PE64 binaries include a `MapFileAndCheckSum`-verified PE32+ CheckSum, `VS_VERSION_INFO`, `RT_MANIFEST`, ASLR, and DEP/NX, so they can be signed directly with Windows SDK `signtool.exe`:

```powershell
.\waml.exe app.waml -o release\MyApp.exe --icon app.ico --app "MyApp" --ver 1.0.0.0 --author "Your Name"
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /f cert.pfx /p <password> release\MyApp.exe
signtool verify /pa /v release\MyApp.exe
```

---

## FAQ

Can Waml compile an existing HTML/CSS/React app?
No. Waml is its own native Win32 programming language with HTML-like markup and JS/TS-style logic. It does not include a browser engine, CSS layout engine, or Node.js runtime.

Does Waml bundle Electron, WebView2, or runtime DLLs?
No. It emits x86-64 machine code that calls Win32 and Common Controls v6 directly. Across the 26 included examples, compiled binaries range from 22,528 to 43,520 bytes.

Does Waml handle Unicode and High-DPI displays?
Yes. Compiled apps call UTF-16LE (`*W`) Win32 APIs with dynamic length sizing, set console output to UTF-8 (`65001`), embed Per-Monitor DPI Awareness v2 manifests, and rescale live on `WM_DPICHANGED`.

How do I run the documentation site locally?

```powershell
cd docs
npm install
npm run dev
```

---

## Author

Created by Nader Mahbub Khan. Run `.\waml.exe --about` to print compiler version and author credits from the binary.
