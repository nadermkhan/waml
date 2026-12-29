# Waml

**Waml** (v3.0) is a compiled native Windows programming language with **HTML-inspired UI markup and JavaScript/TypeScript-style scripting** (`.waml`). Instead of bundling Electron, WebView2, or a CSS engine, its **125,952-byte FASM x86-64 compiler (`waml.exe`)** compiles `.waml` source directly into standalone **28–39 KB native Win32 x86-64 PE64 executables**, daemons, and Windows SCM services.

Created by **Nader Mahbub Khan**.

- **Documentation:** [https://nadermkhan.github.io/waml/](https://nadermkhan.github.io/waml/)
- **Source & Issues:** [https://github.com/nadermkhan/waml](https://github.com/nadermkhan/waml)
- **Author:** Nader Mahbub Khan

---

## Key Specifications

| Metric | Value |
|---|---|
| Compiler size (`waml.exe`) | `151,040 bytes` (~147.5 KB, pure FASM x86-64) |
| Emitted PE64 binary size | `22,528 – 37,376 bytes` across all 19 built-in examples (Debray et al. runtime compaction) |
| UI stack | Native Win32 + Common Controls v6 (`ICC_*` 0xFFFF) |
| Text & file encoding | Full UTF-16LE (`*W`) Win32 GUI + UTF-8 console (`65001`) + arbitrary-size `HeapAlloc` strings |
| DPI handling | Per-Monitor DPI Awareness v2 + live `WM_DPICHANGED` rescaling |
| PE64 hardening | `DYNAMIC_BASE`, `HIGH_ENTROPY_VA`, `NX_COMPAT`, read-only `.rdata`, `.reloc`, PE32+ CheckSum |
| Runtime safety | Vectored Exception Handler (`AddVectoredExceptionHandler`) crash reporter |
| Static analysis | 27 error codes (`E0101`–`E0402`), 9 warning codes (`W0101`–`W0110`), Levenshtein typo recovery |
| External dependencies | None at compile time (only FASM to build `waml.exe`) or runtime |

---

## Quick Start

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

### 2. Build the compiler and run tests

```powershell
# Assemble waml.exe with FASM x86-64, compile all 15 examples (--Werror), and run 4 CLI test suites
powershell -ExecutionPolicy Bypass -File build.ps1
```

### 3. Compile any `.waml` source into a native PE64 `.exe`

```powershell
.\waml.exe examples\showcase.waml -o build\showcase.exe
.\build\showcase.exe
```

---

## CLI Options

```text
waml.exe [options] <source.waml> [-o <output.exe>]
```

| Flag | Purpose |
|---|---|
| `-o <file>` | Output PE64 executable path (defaults to replacing `.waml` with `.exe`) |
| `--cli` | Emit Console subsystem executable (default: GUI) |
| `--icon <file.ico>` | Embed custom Windows `.ico` (`RT_ICON` + `RT_GROUP_ICON` + window icon) |
| `--app <name>` | Set PE `ProductName`, `InternalName`, and Manifest identity name |
| `--ver <a.b.c.d>` | Set PE `FileVersion`, `ProductVersion`, and `VS_FIXEDFILEINFO` |
| `--author <name>` | Set PE `CompanyName` and `LegalCopyright` |
| `--desc <text>` | Set PE `FileDescription` and Manifest `<description>` |
| `--uac <level>` | UAC manifest level: `asInvoker` (default), `highest`, or `admin` |
| `--daemon` | Emit headless background daemon (GUI subsystem, zero console window) |
| `--check`, `-c` | Run compile-time type, null, and safety analysis without emitting a binary |
| `--debug`, `-d` | Dump control tree, symbol table, function table, and PE64 section map |
| `--Werror` | Promote all warnings to errors and abort without writing `.exe` |
| `--no-warn` | Suppress warnings (errors are still reported) |
| `--color` / `--no-color` | Force ANSI color output on or off |
| `--about`, `--version`, `-v` | Print compiler version, feature summary, and author credits |

---

## Language Overview

### Coordinate-Free HTML UI & 24 Native Win32 Controls

All coordinates (`x`, `y`, `w`/`width`, `h`/`height`) are optional. Omit them to stack controls automatically with `<row>`, `<col>`, `<div>`, `<section>`, `<form>`, `<main>`, `<header>`, `<footer>`, and `<br />`, or mix in explicit 96-DPI coordinates wherever pixel alignment matters. Windows are **non-resizable by default**; opt in with `resizable="true"`.

- **Roots & chrome:** `<window>`, `<daemon>`, `<service>`, `<menu>`, `<item>`, `<timer>`
- **Standard controls:** `<label>` (`<p>`, `<span>`), `<button>` (`<btn>`, `shield` flag for UAC), `<input>`, `<password>`, `<textarea>` (`<memo>`), `<checkbox>`, `<radio>`, `<group>` (`<fieldset>`), `<hr>`, `<select>` (`<dropdown>`), `<listbox>` (`<list>`), `<scrollbar>`
- **Common Controls v6:** `<progress>`, `<slider>` (`<range>`), `<statusbar>`, `<tabs>`, `<spinner>`, `<datepicker>`, `<calendar>`, `<tree>`, `<table>` (`<listview>`), `<a>` (`<link>`), `<ip>`, `<hotkey>`
- **Tooltips & options:** `tip="..."` on any control; `<option>` children inside `<select>`, `<listbox>`, `<tabs>`, `<tree>`, and `<table>`.

### Static Types, Null Safety, Modules & Memory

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
- Using a nullable `T?` value directly without `??` or a null guard fails at compile time (`E0316`).
- Namespaced imports (`import "mod.waml" as ns;`) perform compile-time type and arity checks, cycle deduplication, and relative path resolution (`E0401`).

### Native Win32 Dialogs, Room SQLite3 Database, C FFI, Daemons & UAC

- **Room-Style Database (`db.*`, built-in `winsqlite3.dll`):** Zero-bundle ACID SQLite3 (WAL mode, foreign keys, schema migration versioning via `PRAGMA user_version`), Room-style CRUD (`db.open`, `db.table`, `db.insert(table, map)`, `db.findAll`, `db.findById`, `db.getText`, `db.getInt`, `db.deleteById`, `db.count`), parameterized prepared statements (`db.prepare`, `db.bindInt`, `db.bindText`, `db.bindNull`, `db.step`, `db.colInt`, `db.colText`, `db.colCount`, `db.finalize`), transactions (`db.begin`, `db.commit`, `db.rollback`), raw queries (`db.exec`, `db.query`, `db.queryInt`, `db.queryText`), `db.lastId`, `db.changes`, `db.error`, `db.version`, `db.setVersion`, `db.close`. See [examples/room_tasks.waml](examples/room_tasks.waml) and [examples/db_test.waml](examples/db_test.waml).
- **Dialogs:** `alert`, `info`, `warn`, `error`, `confirm`, `confirmCancel`, `retryCancel`, `msgBox`, modal `prompt`, `openFile`, `saveFile`, `pickFolder`, `pickColor`, `pickFont`, `printDialog`, `aboutDialog`.
- **C FFI:** Declarative `extern "dll.dll" function Name(...): RetType [as "CExport"];` trampolines (up to 8 arguments) plus dynamic `ffi.open`, `ffi.sym`, `ffi.call`, `ffi.cstr`, `ffi.close`.
- **Daemons & SCM Services:** Named-mutex `daemon.singleInstance()`, tray icons & notifications (`daemon.tray`, `daemon.notify`), atomic kernel-append logs (`daemon.log`), SCM registration (`daemon.install`, `daemon.uninstall`), and automatic standalone fallback when not launched by the Service Control Manager.
- **Least-Privilege UAC:** Default `asInvoker` manifest, compile-time `W0110` warning on static `uac="admin"`, native `<button shield>` (`BCM_SETSHIELD`), and on-demand `uac.isElevated()`, `uac.elevate()`, and `uac.runAs()`.

---

## Compile-Time Diagnostics

Waml includes a Toulmin-structured diagnostic engine in [src/diag.inc](src/diag.inc) with multi-line context, exact caret spans, ANSI color output, and an x86-64 Levenshtein edit-distance engine for `"did you mean '...'?"` suggestions:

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

- **27 Error codes:** `E0101`–`E0103` (lexer), `E0201`–`E0206` (HTML), `E0301`–`E0316` (JS/DOM/types/null safety), `E0401`–`E0402` (modules & `.ico` resources).
- **9 Warning codes:** `W0101`–`W0104`, `W0106`–`W0110` (bounds, zero-size controls, unused symbols/functions, buttons without `onclick`, unreachable code, shadowing, duplicate `<window>`, static `uac="admin"`).

See the full searchable diagnostic table on the [documentation site](https://nadermkhan.github.io/waml/#/diagnostics).

---

## Research Foundation

1. **Barik et al. (2018)** — *"How Should Compilers Explain Problems to Developers?"* (ESEC/FSE 2018). Toulmin diagnostic layout.
2. **Barik et al. (2017)** — *"Do Developers Read Compiler Error Messages?"* (ICSE 2017). Visual hierarchy and low cognitive load.
3. **Becker et al. (2019)** — *"Compiler Error Messages Considered Unhelpful"* (ITiCSE-WGR 2019). Plain-language beginner phrasing.
4. **Traver (2010)** — *"On Compiler Error Messages: What They Say and What They Mean"* (`10.1155/2010/602570`). Symptom-vs-cause citations.
5. **Marceau, Fisler & Krishnamurthi (2011)** — *"Measuring the Effectiveness of Error Messages Designed for Novice Programmers"* (SIGCSE 2011). Exact construct highlight spans.
6. **Levenshtein (1966)** — *"Binary Codes Capable of Correcting Deletions, Insertions, and Reversals"* (*Soviet Physics Doklady*, 10(8), 707–710). Edit-distance typo recovery in x86-64.
7. **Saltzer & Schroeder (1975)** — *"The Protection of Information in Computer Systems"* (*Proc. IEEE*, 63(9), 1278–1308). Least-privilege UAC default and `W0110`.
8. **Motiee, Hawkey & Beznosov (2010)** — *"Do Windows Users Follow the Principle of Least Privilege?"* (SOUPS 2010). Explicit `<button shield>` elevation cues.
9. **Candea et al. (2004)** — *"Microreboot"* (OSDI 2004) & **Stevens & Rago**, *APUE*. Stateless daemonization, single-instance mutex, `<=50ms` SCM stop polling, and atomic `FILE_APPEND_DATA` logging.
10. **McKeeman (1965)** — *"Peephole Optimization"* (*Communications of the ACM*, 8(7), 443–444). Immediate store-then-reload elision/register-forwarding and self-move elimination in `src/codegen.inc`.
11. **Debray et al. (2000)** — *"Compiler Techniques for Code Compaction"* (*ACM TOPLAS*, 22(2), 378–415). Per-binary runtime tree-shaking via `rt_used[RT_MAX]` so optional subsystems (`db.*`, `daemon.*`, `uac.*`, dialogs) are emitted only when called.
12. **Celis, Larson & Munro (1985)** — *"Robin Hood Hashing"* (FOCS 1985). Informed replacing Waml's fixed 64-slot linear-scan map with an O(1) open-addressed FNV-1a hash map, tombstone deletion, and automatic 2x resizing at 70% load (`src/map_runtime.inc`).

---

## Project Layout

```text
waml/
  src/
    waml.asm            # Compiler entry point, CLI flags, file I/O
    defs.inc            # Tokens, control kinds, PE64 & runtime constants
    diag.inc            # Diagnostic renderer, Levenshtein engine, static analyzer, --debug dumper
    html_parser.inc     # HTML UI parser & compile-time validation
    lexer.inc           # JavaScript lexer with exact byte-offset spans
    codegen.inc         # x86-64 machine code & RIP-relative fixup emitter
    runtime.inc         # Native Win32 runtime (ComCtl v6, DPI v2, dialogs, daemons, UAC, crash handler)
    parser.inc          # JS parser, type/null/DOM checks & Win32 glue
    db_parser.inc       # Room-style SQLite3 (db.*) parser bindings
    map_runtime.inc     # O(1) FNV-1a open-addressed hash map with 2x auto-grow & tombstones
    db_runtime.inc      # winsqlite3.dll runtime (ACID, WAL, migrations, parameterized CRUD)
    pe_emit.inc         # Standalone PE64 emitter (.text, .rdata, .data, .rsrc, .reloc)
  examples/             # 20 .waml files (19 apps/tests + math_mod.waml) & waml.ico
  docs/                 # React + Vite SWC static documentation site (GitHub Pages, SEO/AEO ready)
  build.ps1             # Assembles waml.exe, compiles all examples (--Werror), runs CLI tests
  .github/workflows/    # GitHub Pages deployment workflow for docs/
```

---

## Production Code Signing

Waml-emitted PE64 binaries include a valid `MapFileAndCheckSum`-verified PE32+ CheckSum, `VS_VERSION_INFO`, `RT_MANIFEST`, ASLR, and DEP/NX, ready for Windows Authenticode signing:

```powershell
.\waml.exe app.waml -o release\MyApp.exe --icon app.ico --app "MyApp" --ver 1.0.0.0 --author "Your Name"
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /f cert.pfx /p <password> release\MyApp.exe
signtool verify /pa /v release\MyApp.exe
```

---

## FAQ

**What is Waml?**
Waml is a compiled programming language that uses HTML and JavaScript/TypeScript-like syntax to build standalone native Windows x86-64 Win32 applications, daemons, and SCM services. Its compiler is written in FASM x86-64 assembly.

**Does Waml bundle Electron, WebView2, or a browser engine?**
No. Waml compiles directly to native x86-64 machine code and calls Windows Win32 and Common Controls v6 APIs directly. Typical GUI binaries are 28–39 KB.

**Does Waml support Unicode and High-DPI displays?**
Yes. Every compiled binary uses UTF-16LE (`*W`) Win32 APIs, UTF-8 console output (`65001`), embedded Per-Monitor DPI Awareness v2 manifests, and live `WM_DPICHANGED` rescaling.

**How do I run the documentation site locally?**
```powershell
cd docs
npm install
npm run dev
```

---

## Author

Created and designed by **Nader Mahbub Khan**. Run `.\waml.exe --about` to view compiler version and author credits from the binary.
