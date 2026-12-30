# Waml

Waml (v3.0) is a compiled Windows programming language that pairs HTML-inspired markup for native Win32 controls with statically typed JavaScript/TypeScript-style logic in `.waml` files. Its single-pass compiler (`waml.exe`, `242,176 bytes`) is written in FASM x86-64 assembly and emits standalone `25,088–47,616 byte` Windows x86-64 PE64 executables, console utilities, headless daemons, and Windows SCM services without Electron, WebView2, an external linker, or runtime DLLs.

![Waml v3.0 Overview](manual/assets/waml-hero.png)

- Interactive Web Docs: https://nadermkhan.github.io/waml/
- Source and Issues: https://github.com/nadermkhan/waml
- Author: Nader Mahbub Khan

---

## Documentation

Each subsystem has its own standalone manual under `manual/`:

| Manual | Topics Covered |
|---|---|
| [Compiler Architecture & PE64 Format](manual/architecture.md) | 4-phase single-pass pipeline, constant folding, strength reduction, McKeeman peephole, Debray tree-shaking, 5-section PE64 layout, 155-API IAT, `src/` file map |
| [Language Reference](manual/language.md) | `let`/`const`/`state`, static types, `T?`/`??` null safety, SSE2 `float` & `Math.*`, nominal `struct` & `Task[]`, loops (`break`/`continue`/`for..of`), LIFO `defer`, `import` modules, arrays & FNV-1a maps |
| [Win32 UI, Layout, Dark Mode & Graphics](manual/ui-and-graphics.md) | `<window>` lifecycle & events, all 26 native Win32/ComCtl v6 controls + 17-bit `E0207` schema, optional auto-layout & `anchor`/`flex`, `<menu>`/`<contextmenu>`/`shortcut`, modal `<dialog>`, reactive `state`/`{{...}}`, Windows 11 Dark Mode, `<canvas>`, GDI+ `<img>`, single-EXE `embed:` `.rsrc` assets |
| [Runtime, Memory, Concurrency & Crash Traces](manual/runtime-and-memory.md) | Four-tier memory model, Hoard/TLS 64 KB Hanson arenas, Perceus scope-exit drops, Tofte-Talpin escape promotion, O(1) FNV-1a hash maps, `task.run`/`task.spawn` actor UI marshaling, ASLR-safe VEH PC-to-line crash reporting |
| [Standard Library, SQLite3, HTTP, FFI, Daemons & UAC](manual/stdlib-and-system.md) | String stdlib, RFC 8259 `json.*`, `winhttp.dll` `http.*`, `winsqlite3.dll` `db.*`, OS essentials (`env`, `fs`, `clipboard`, `process`), native Windows dialogs, declarative `extern` & `ffi.*`, `<daemon>`/`<service>` SCM lifecycle, least-privilege `uac.*` |
| [Diagnostics, CLI Reference, Testing & VS Code](manual/diagnostics-and-ide.md) | All 31 error codes (`E0101`–`E0403`) & 9 warning codes (`W0101`–`W0110`), full CLI option reference, `--check --json` IDE schema, `vscode-waml` extension, and `build.ps1` verification suites |
| [Research Bibliography](manual/research.md) | All 29 peer-reviewed papers and systems texts mapped directly to the engineering problems they solved and their `src/` implementations |

---

## Verified Specifications

| Metric | Measured Value |
|---|---|
| Compiler binary (`waml.exe`) | `242,176 bytes` (~236.5 KB, FASM x86-64, 5 passes) |
| Emitted PE64 executables | `25,088 – 47,616 bytes` across 35 built-in examples (`--Werror`) |
| UI stack | 26 native Win32 & Common Controls v6 (`0xFFFF`) widgets, Per-Monitor DPI v2 + `WM_DPICHANGED`, `IsDialogMessageW` Tab navigation, modal `<dialog>`, reactive `state`/`{{...}}`, Windows 11 Dark Mode, GDI+ `<img>` (`embed:` in `.rsrc`), double-buffered `<canvas>` |
| System DLL imports | 155 APIs across 8 core DLLs (`kernel32`, `user32`, `gdi32`, `comctl32`, `shell32`, `comdlg32`, `ole32`, `advapi32`); optional DLLs (`winsqlite3`, `winhttp`, `gdiplus`, `dwmapi`, `uxtheme`) loaded dynamically on demand |
| Encoding & buffers | UTF-16LE (`*W`) Win32 GUI, UTF-8 (`65001`) console, dynamic `HeapAlloc` spillover beyond 4,095 units |
| PE64 hardening | `DYNAMIC_BASE`, `HIGH_ENTROPY_VA`, `NX_COMPAT`, read-only `.rdata`, base `.reloc`, RFC 1071 PE32+ CheckSum |
| Diagnostics | 31 error codes (`E0101`–`E0403`), 9 warning codes (`W0101`–`W0110`), 17-bit per-control capability schema (`E0207`), length-scaled Levenshtein suggestions, `--check --json` IDE output |
| External dependencies | FASM to assemble `waml.exe`; zero external runtime dependencies for compiled apps |

---

## Quick Start

### 1. Write a `.waml` application

Coordinates are optional (`<row>`, `<col>`, `<div>`, and `<window>` auto-layout position controls automatically), reactive `state` bindings sync directly to Win32 controls without a virtual DOM, and `<dialog>` creates native modal sub-windows:

```html
<window title="Counter" width=360 height=180 theme="dark">
  <label>Progress: {{count}}%</label>
  <progress value={{count}} />
  <row>
    <button onclick="step()">+25%</button>
    <button onclick="reset()">Reset</button>
    <button onclick="close()">Quit</button>
  </row>
</window>

<script>
  state count: int = 25;

  function step() {
    if (count < 100) {
      count = count + 25;
    }
  }

  function reset() {
    count = 0;
  }
</script>
```

### 2. Assemble `waml.exe` and run the verification suite

```powershell
# Assembles waml.exe, runs 39 FASM unit tests, compiles all 35 examples (--Werror),
# and executes CLI, GUI, daemon, WinHTTP, crash-trace, and negative compiler checks
powershell -ExecutionPolicy Bypass -File build.ps1

# Optional: specify a custom FASM path (also reads FASM_EXE, FASM_DIR, or PATH)
.\build.ps1 -FasmPath C:\fasm\FASM.EXE
```

### 3. Compile and inspect any `.waml` file

```powershell
# Compile to a native Windows x86-64 PE64 executable
.\waml.exe examples\showcase.waml -o build\showcase.exe
.\build\showcase.exe

# Type-check and emit structured JSON metadata without writing an .exe
.\waml.exe --check --json examples\tier3_opt_test.waml
```

See [manual/diagnostics-and-ide.md](manual/diagnostics-and-ide.md) for the full list of CLI flags (`--cli`, `--daemon`, `--icon`, `--app`, `--ver`, `--author`, `--desc`, `--uac`, `--debug`, `--Werror`, `--no-warn`).

---

## Core Capabilities

- Native Win32 UI and graphics: 26 standard and Common Controls v6 widgets, optional coordinate-free auto-layout, `anchor`/`flex` `DeferWindowPos` window resizing, `<window>` lifecycle hooks (`onload`, vetoable `onclose`, `onunload`, `onresize`, `onkeydown`, `onfocus`, `onblur`, `ondrop`), `<menu>`/`<contextmenu>`/`shortcut` native accelerator tables, modal `<dialog>`, reactive `state`/`{{...}}`, Windows 11 Dark Mode, double-buffered `<canvas>`, GDI+ `<img>`, and single-EXE `embed:` `.rsrc` asset bundling. Details in [manual/ui-and-graphics.md](manual/ui-and-graphics.md).
- Statically typed language and inline optimizer: `int`, SSE2 binary64 `float` (`Math.*`), `string`, `bool`, `array`, typed `T[]`/`Task[]`, FNV-1a `map`, `ptr`, nominal `struct`, non-nullable defaults (`T?`/`??`), `import` modules, `for..of`, `break`/`continue`, lexical LIFO `defer`, constant folding, algebraic strength reduction, McKeeman peephole optimization, and Debray runtime tree-shaking. Details in [manual/language.md](manual/language.md) and [manual/architecture.md](manual/architecture.md).
- Deterministic memory, threads, and crash traces: Hoard/TLS per-thread 64 KB Hanson arenas, Perceus scope-exit drops for local strings, Tofte-Talpin escape promotion on worker thread teardown, `task.run`/`task.spawn` native Win32 threads with `WM_APP + 1` UI-thread marshaling, and ASLR-safe Vectored Exception Handler PC-to-line crash reporting without PDB files. Details in [manual/runtime-and-memory.md](manual/runtime-and-memory.md).
- System and application stack: Tree-shaken string stdlib, strict RFC 8259 `json.*`, `winhttp.dll` TLS `http.*`, built-in `winsqlite3.dll` Room-style `db.*` (WAL, transactions, prepared statements, typed bindings), OS APIs (`env`, `fs`, `clipboard`, `process`), native Windows dialogs, declarative `extern` and dynamic `ffi.*`, headless `<daemon>`/`<service>` SCM apps, and least-privilege `uac.*`. Details in [manual/stdlib-and-system.md](manual/stdlib-and-system.md).
- Compiler-backed diagnostics and VS Code extension: Single-line Toulmin diagnostics with 17-bit per-control attribute schema checks (`E0207`), script member checks (`E0306`), length-scaled Levenshtein suggestions, and `vscode-waml/` wired directly to `waml.exe --check --json` for live diagnostics, Quick Fixes, IntelliSense, and F5 Build & Run. Details in [manual/diagnostics-and-ide.md](manual/diagnostics-and-ide.md).

---

## Verification and Code Signing

`build.ps1` runs every check locally and in GitHub Actions (`.github/workflows/ci-windows.yml`):

- 39/39 pure FASM x86-64 assembly unit tests (`tests/unit_lifecycle_test.asm`)
- 35/35 example programs compiled cleanly under `--Werror` (`25,088 – 47,616 bytes`)
- 13 CLI language, stdlib, SQLite3, memory, hash-map, TLS arena, and optimizer suites
- 8 Win32 GUI, daemon, modal `<dialog>`, reactive `state`, embedded asset, Dark Mode, and >10 KB UTF-8 `<textarea>` E2E suites
- 9/9 live loopback WinHTTP HTTPS/HTTP E2E checks
- Live ASLR-safe VEH crash trace verification (`waml crash: exception 0xC0000005 at tier2_crash_test.waml:6`)
- 11 negative compiler, CLI flag, JSON metadata, and optimizer regression checks
- 6/6 `vscode-waml` extension unit tests (`npm test`)

Because emitted PE64 executables include a verified PE32+ CheckSum, `VS_VERSION_INFO`, `RT_MANIFEST`, ASLR, and DEP/NX, they sign directly with Windows SDK `signtool.exe`:

```powershell
.\waml.exe app.waml -o release\MyApp.exe --icon app.ico --app "MyApp" --ver 1.0.0.0 --author "Your Name"
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /f cert.pfx /p <password> release\MyApp.exe
signtool verify /pa /v release\MyApp.exe
```

---

## Project Layout

```text
waml/
  src/                  # FASM x86-64 compiler, parser, codegen, PE64 emitter, and tree-shaken runtimes (24 files)
  manual/               # Standalone technical manuals (7 guides + architectural diagrams in manual/assets/)
  examples/             # 36 .waml files (35 apps/tests + math_mod.waml) and waml.ico
  tests/                # Pure FASM x86-64 assembly unit tests (unit_lifecycle_test.asm, 39 tests)
  vscode-waml/          # Visual Studio Code extension backed by waml.exe --check --json
  docs/                 # React + Vite SWC static documentation site (GitHub Pages)
  build.ps1             # Full FASM build and end-to-end verification script
  .github/workflows/    # Windows CI (ci-windows.yml) and GitHub Pages deployment (deploy-docs.yml)
```

---

## FAQ

### Can Waml compile an existing HTML/CSS/React web app?

No. Waml is a native Win32 programming language that borrows HTML-like markup and JS/TS-like syntax. It has no browser engine, CSS engine, or Node.js runtime.

### Does Waml ship Electron, WebView2, or external runtime DLLs?

No. Compiled apps execute native x86-64 machine code calling Windows system DLLs directly (`25–47 KB` per binary).

### How do I run the interactive documentation site locally?

```powershell
cd docs
npm install
npm run dev
```

---

## Author

Created by Nader Mahbub Khan. Run `.\waml.exe --about` to print compiler version information and author credits directly from the binary.
