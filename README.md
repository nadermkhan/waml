# Waml

Waml (v3.0) is a compiled Windows programming language that uses HTML-inspired tags for native Win32 controls and JavaScript/TypeScript-style logic in `.waml` files. Its compiler (`waml.exe`, 242,176 bytes) is written in FASM x86-64 assembly and emits standalone 25,088–47,616 byte Windows x86-64 PE64 executables, console tools, background daemons, and Windows SCM services. It does not bundle Electron, WebView2, a CSS engine, or runtime DLLs.

- Documentation: https://nadermkhan.github.io/waml/
- Source and issues: https://github.com/nadermkhan/waml
- Author: Nader Mahbub Khan

---

## Key specifications

| Metric | Value |
|---|---|
| Compiler binary (`waml.exe`) | `242,176 bytes` (~236.5 KB, FASM x86-64) |
| Emitted PE64 binary size | `25,088 – 47,616 bytes` across 35 built-in examples |
| UI stack | Native Win32 + Common Controls v6 (`ICC_*` `0xFFFF`), modal `<dialog>`, reactive `state`/`{{...}}`, `IsDialogMessageW` Tab navigation, Windows 11 Dark Mode, GDI+ `<img>` (`embed:` in `.rsrc`) & 2D `<canvas>` |
| Encoding | UTF-16LE (`*W`) Win32 GUI + UTF-8 console (`65001`) + dynamic `HeapAlloc` buffers |
| DPI scaling | Per-Monitor DPI Awareness v2 + live `WM_DPICHANGED` rescaling |
| PE64 hardening | `DYNAMIC_BASE`, `HIGH_ENTROPY_VA`, `NX_COMPAT`, read-only `.rdata`, `.reloc`, PE32+ CheckSum |
| Runtime safety | Vectored Exception Handler (`AddVectoredExceptionHandler`) with ASLR-safe PC-to-line crash stack traces |
| Static analysis | 31 error codes (`E0101`–`E0403`), 9 warning codes (`W0101`–`W0110`), 17-bit per-control attribute schema (`E0207`), scoped Levenshtein suggestions, `--check --json` IDE metadata |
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
# Assembles waml.exe, compiles all 35 examples (--Werror), and runs ASM, CLI, GUI, HTTP, and compiler checks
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
| `--json` | Emit structured JSON diagnostics, controls (+17-bit capability masks), structs, functions, and symbols for IDEs |
| `--debug`, `-d` | Dump control tree, symbol table, function table, and PE64 section map |
| `--Werror` | Promote all warnings to errors and abort without writing `.exe` |
| `--no-warn` | Suppress warnings (errors are still reported) |
| `--color` / `--no-color` | Force ANSI color output on or off |
| `--about`, `--version`, `-v` | Print compiler version, feature summary, and author credits |

---

## Language overview

### Auto-layout UI, 26 native Win32 controls, Dark Mode, `<contextmenu>`, `<img>`, and `<canvas>`

Coordinates (`x`, `y`, `w`/`width`, `h`/`height`) are optional. Omit them to stack controls with `<row>`, `<col>`, `<div>`, `<section>`, `<form>`, `<main>`, `<header>`, `<footer>`, and `<br />`, or mix in explicit 96-DPI pixel coordinates where you want exact placement. Windows default to non-resizable; opt in with `resizable="true"`, and add `anchor="fill"` / `anchor="bottom,right"` / `flex="1"` on child controls for flicker-free atomic `DeferWindowPos` reflow on `WM_SIZE`.

- Roots and chrome: `<window>` (optional `theme="dark"` for Windows 11 `DWMWA_USE_IMMERSIVE_DARK_MODE`, `DarkMode_Explorer`, and dark `WM_ERASEBKGND`/`WM_CTLCOLOR*` brushes), modal `<dialog id="..." title="..." width=... height=...>` sub-windows (`dlg.open()` / `dlg.close()` with true owner disabling, nested `IsDialogMessageW` Tab loop, and full auto-layout), `<daemon>`, `<service>`, `<menu>`, `<contextmenu>` (right-click `WM_CONTEXTMENU` and tray popup via `TrackPopupMenuEx`), `<item>`, `<timer>`
- Reactive state bindings: declare reactive globals with `state count: int = 25;` and bind them directly in markup with `<label>Count: {{count}}</label>` or `<progress value={{count}} />`. Compiled straight to native Win32 `SetWindowTextW` / `SendMessageW` updates with zero virtual DOM (`RT_SYNC_BINDINGS`). See [examples/tier3_dialog_state_test.waml](examples/tier3_dialog_state_test.waml).
- Standard controls: `<label>` (`<p>`, `<span>`), `<button>` (`<btn>`, optional `shield` flag for UAC), `<input>`, `<password>`, `<textarea>` (`<memo>`), `<checkbox>`, `<radio>`, `<group>` (`<fieldset>`), `<hr>`, `<select>` (`<dropdown>`), `<listbox>` (`<list>`), `<scrollbar>`
- Common Controls v6 & 2D graphics: `<progress>`, `<slider>` (`<range>`), `<statusbar>`, `<tabs>`, `<spinner>`, `<datepicker>`, `<calendar>`, `<tree>`, `<table>` (`<listview>`), `<a>` (`<link>`), `<ip>`, `<hotkey>`, `<img>` (`gdiplus.dll` PNG/JPG/BMP loader + runtime `img.src = ...`), and double-buffered `<canvas>` (`.clear`, `.fillRect`, `.drawRect`, `.drawLine`, `.fillCircle`, `.drawText`, `.drawImage`). Both `<img src="embed:logo.png">` and `canvas.drawImage(..., "embed:logo.png")` bundle raw asset bytes into the PE64 `.rsrc` `RT_RCDATA` section and load via `CreateStreamOnHGlobal` + `GdipLoadImageFromStream` with zero external files (`E0403` if missing). See [examples/dark_gfx_test.waml](examples/dark_gfx_test.waml) and [examples/tier1_ui_embed_test.waml](examples/tier1_ui_embed_test.waml).
- Standard form attributes & keyboard navigation: `placeholder="..."` (`EM_SETCUEBANNER` on `<input>`/`<password>`), `disabled` (`EnableWindow(hwnd, FALSE)` on interactive controls), `readonly` (`EM_SETREADONLY` on `<input>`/`<password>`/`<textarea>`), `tip="..."` tooltips, `<option>` children, and native `WS_TABSTOP` + `IsDialogMessageW` Tab/Shift+Tab focus cycling.

### Window and daemon lifecycle hooks and events

Declare lifecycle and desktop event handlers directly on `<window>`, `<daemon>`, and `<service>`. Apps that omit a hook emit zero dispatch code for it (`build/hello.exe` stays `24,064 bytes`).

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
- 64-bit IEEE-754 SSE2 `float` (`float`/`f64`/`double`): automatic `int`→`float` widening, unary negation, `Float(x)`/`parseFloat(x)`, `Math.sqrt`/`abs`/`floor`/`ceil`/`round`/`sin`/`cos`, JSON float round-tripping (`json.getFloat` + tag `8` serialization), and Debray tree-shaken `src/float_runtime.inc`.
- Typed arrays (`string[]`, `int[]`, `float[]`, `bool[]`, and struct arrays `Task[]`) propagate element types to `arr[i]`, `.split()`, and `for (let item of arr)`, so `names[0].toUpperCase()` and `tasks[0].title` work without casts.
- Compile-time optimizer: folds integer constant expressions (`+`, `-`, `*`, `/`, `%`, unary `-`, `!`) at compile time and performs algebraic strength reduction (`x + 0`, `x - 0`, `x * 1`, `x * 0`, power-of-2 `shl rax, k`, and spill-free `add`/`sub rax, imm32`), reported via `--check --json` `stats`. See [examples/tier3_opt_test.waml](examples/tier3_opt_test.waml).
- Loop control & scoped cleanup: `break` and `continue` inside `while`, `for (init; cond; step)` (with `continue` executing `step`), and `for (let|const|var x of arr)` across up to 32 nested loops (`E0317` outside a loop), plus lexical LIFO `defer stmt;` / `defer { ... }` cleanups executed before every early `return` and function/handler exit while preserving the pre-defer return value (`E0318` at top-level or `return` inside `defer`). See [examples/tier1_lang_test.waml](examples/tier1_lang_test.waml) and [examples/tier2_defer_test.waml](examples/tier2_defer_test.waml).
- Compile-time nominal `struct Name { field: T; ... }` records with `new Name(...)` constructor arity/type checking (`E0304`/`E0313`), compile-time field lookup (`E0305` on unknown fields), O(1) `[reg + offset]` loads/stores, typed field mutations with string freeing, and struct function parameters/returns. See [examples/float_struct_test.waml](examples/float_struct_test.waml).
- Maps use an O(1) open-addressed FNV-1a hash table (`src/map_runtime.inc`) with tombstone deletion, type-tagged values, heap-copied keys and string values, and 2x resizing at 70% load.
- Namespaced imports (`import "mod.waml" as ns;`) check types and argument counts at compile time, deduplicate cycles, resolve relative paths (`E0401`), and report errors against the module's own filename and line number.
- Overwritten string variables and map string entries free their previous heap allocation.
- Perceus-style scope-exit drops free non-escaping local `string` variables automatically on function return (preserving returned local strings through the Hanson arena), and `mem.freeArr(a)` / `mem.freeMap(m)` / `mem.liveStrings()` support explicit collection cleanup and leak checks.
- Transient string transforms and `json.stringify()` allocate from Hoard/TLS thread-local Hanson 64 KB bump-pointer arenas (`TlsAlloc`/`TlsGetValue`, automatic worker-thread cleanup on exit, automatic reset per daemon tick, plus `arena.reset()`, `arena.used()`, `arena.slabs()`, `arena.resets()`).
- Background workers (`task.run(workFn, doneFn)`, `task.spawn(workFn)`, `task.join(h)`, `task.joinStr(h)`, `task.active()`, `task.sleep(ms)`) run blocking work on native Win32 threads without racing on arena state and marshal GUI callbacks back onto the UI thread via `PostMessageW(WM_APP + 1)`. See [examples/task_layout_test.waml](examples/task_layout_test.waml), [examples/arena_mem_test.waml](examples/arena_mem_test.waml), and [examples/os_tls_test.waml](examples/os_tls_test.waml).

### OS essentials, SQLite3 (`db.*`), HTTPS (`http.*`), JSON (`json.*`), string stdlib, dialogs, C FFI, daemons, and UAC

- OS essentials (tree-shaken in `src/os_runtime.inc`): `env.args()` (`CommandLineToArgvW` → `string[]`), `env.get(name)`, `fs.exists(p)`, `fs.isDir(p)`, `fs.mkdir(p)`, `fs.remove(p)`, `fs.listDir(p)` (`FindFirstFileW` → `string[]`), `fs.read(p)`, `fs.write(p, s)`, `clipboard.set(s)` / `clipboard.get()` (`CF_UNICODETEXT`), and `process.run(cmd)` / `process.exitCode()` (hidden piped `CreateProcessW` capturing stdout + stderr). See [examples/os_tls_test.waml](examples/os_tls_test.waml).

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

The diagnostic engine in [src/diag.inc](src/diag.inc) emits concise, single-line-focused diagnostics with caret spans, ANSI color output, per-control attribute schema checking (`E0207`) & member checking (`E0306`), and length-scaled, scope-aware Levenshtein suggestions:

```text
error[E0207]: unsupported attribute 'shield'
   --> app.waml:2:19
    |
  2 |   <label id="lbl" shield>Ready</label>
    |                   ^^^^^^ not supported on <label>
    |
    = help: shield is only valid on <button>
```

- 31 error codes: `E0101`–`E0103` (lexer), `E0201`–`E0207` (HTML & 17-bit per-control attribute capability schema), `E0301`–`E0318` (JS, per-control DOM members, structs, types, null safety, loop control, `defer`), `E0401`–`E0403` (modules, `.ico` icons, and `embed:` assets).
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
19. Berger et al. (2000), *"Hoard: A Scalable Memory Allocator for Multithreaded Applications"* (ASPLOS 2000): per-thread TLS Hanson arenas (`TlsAlloc`/`TlsGetValue`) eliminating cross-thread allocation races and false sharing across concurrent `task.spawn` workers.
20. Porter and Duff (1984), *"Compositing Digital Images"* (SIGGRAPH 1984): off-screen double-buffered `<canvas>` compositing (`CreateCompatibleDC` + `BitBlt` on `WM_PAINT`) and GDI+ `<img>` rendering.
21. Goldberg (1991), *"What Every Computer Scientist Should Know About Floating-Point Arithmetic"* (*ACM Computing Surveys*, 23(1), 5–48): native x86-64 SSE2 binary64 `float` arithmetic, `ucomisd` comparisons, and range-reduced `Math.*` kernels.
22. Cardelli (1997), *"Type Systems"* (*Handbook of Computer Science and Engineering*), and Pierce (2002), *Types and Programming Languages* (MIT Press): compile-time nominal `struct` records (`O(1)` field offset lowering) and typed `T[]` element propagation.
23. Visser (GTTSE 2008 / *IEEE Software* 2009), *"WebDSL: A Case Study in Domain-Specific Language Engineering"* & *"Separation of Concerns and Linguistic Integration in the WebDSL Web Programming Language"*: compile-time 17-bit per-control attribute capability schema (`E0207`) and script-side member validation (`E0306`) across all 26 Win32 controls.
24. Denny, Becker, Prather et al. (CHI 2021), *"On Designing Programming Error Messages for Novices: Readability and its Constituent Factors"*, Prather et al. (ICER 2017), *"On Novices' Interaction with Compiler Error Messages"*, and Kohn (SIGCSE 2019), *"The Error Behind The Message"*: concise non-repetitive single-line diagnostics, length-scaled Levenshtein thresholds, and struct-scoped field suggestions.
25. Tofte and Talpin (1997), *"Region-Based Memory Management"* (*Information and Computation*, 132(2), 109–176): escaping worker-arena strings are promoted to the process heap before worker TLS slab teardown (`RT_ARENA_THREAD_CLEANUP`).
26. Weimer and Necula (2004), *"Finding and Preventing Run-Time Error Handling Mistakes"* (OOPSLA 2004): lexical LIFO `defer` compensations running before every early return and function/handler exit.
27. Erdweg et al. (2013), *"The State of the Art in Language Workbenches"* (SLE 2013): single compiler frontend (`waml --check --json`) serving structured diagnostics, capability masks, inferred struct/array types, and imported symbols directly to `vscode-waml`.
28. Muchnick (1997), *Advanced Compiler Design and Implementation* (Morgan Kaufmann): compile-time constant folding, algebraic identity elimination, power-of-2 shift strength reduction, and spill-free immediate ALU lowering.
29. Czaplicki and Chong (2013), *"Asynchronous Functional Reactive Programming for GUIs"* (PLDI 2013, Elm): declarative `state` variables and `{{...}}` UI bindings lowered directly to static Win32 control sync calls (`RT_SYNC_BINDINGS`).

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
    arena_runtime.inc   # Debray-compacted Hoard/TLS per-thread Hanson 64KB slab arena & destructors
    os_runtime.inc      # Debray-compacted OS essentials (env, fs, clipboard, process)
    gfx_runtime.inc     # Debray-compacted Windows 11 Dark Mode, GDI+ <img> & double-buffered <canvas>
    float_runtime.inc   # Debray-compacted SSE2 binary64 float formatting, parsing & Math.*
    json_http_parser.inc # Parser bindings for json.* and http.*
    task_arena_parser.inc # Parser bindings for task.* and arena.*
    os_gfx_parser.inc   # Parser bindings for env.*, fs.*, clipboard.*, process.*
    struct_canvas_parser.inc # Compile-time struct definitions, new, field lookup & SSE2 helpers
    db_runtime.inc      # winsqlite3.dll runtime (ACID, WAL, migrations, typed parameterized CRUD)
    db_parser.inc       # Room-style SQLite3 (db.*) parser bindings
    parser.inc          # JS parser, type/null/DOM checks, Perceus drops & Win32 glue
    pe_emit.inc         # Standalone PE64 emitter (.text, .rdata, .data, .rsrc, .reloc)
  examples/             # 30 .waml files (29 apps/tests + math_mod.waml) & waml.ico
  tests/                # Pure FASM x86-64 assembly unit tests (unit_lifecycle_test.asm, 35 tests)
  vscode-waml/          # VS Code extension (TextMate grammar, live waml.exe diagnostics, IntelliSense, Quick Fixes, F5 run)
  docs/                 # React + Vite SWC static documentation site (GitHub Pages)
  build.ps1             # Assembles waml.exe, compiles 29 examples (--Werror), runs ASM/CLI/GUI/HTTP/compiler checks
  .github/workflows/    # Windows CI (ci-windows.yml) and GitHub Pages deployment (deploy-docs.yml)
```

---

## VS Code extension

The `vscode-waml/` directory contains a zero-runtime-dependency Visual Studio Code extension for `.waml` files with:

- TextMate syntax highlighting for Waml HTML UI tags, inline event attributes, and embedded `<script>` blocks
- Live `waml.exe --no-color --check` diagnostics on save and while typing (debounced)
- Quick Fix lightbulbs wired directly to Waml's x86-64 Levenshtein `did you mean '...'?` suggestions
- Context-aware IntelliSense, hover docs, and Go-to-Definition for controls (`id`), `struct` records, `function`s, `import`ed modules, and built-in APIs (`env`, `fs`, `clipboard`, `process`, `db`, `http`, `json`, `task`, `arena`, `Math`, `<canvas>`)
- One-click **Compile** (`Ctrl+Shift+B`), **Build and Run** (`F5`), and **Inspect AST & PE64 Map** (`--debug`) commands

```powershell
cd vscode-waml
npm install
npm test
npm run package
code --install-extension waml-lang-3.0.0.vsix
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
No. It emits x86-64 machine code that calls Win32 and Common Controls v6 directly. Across the 29 included examples, compiled binaries range from 24,064 to 46,080 bytes.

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
