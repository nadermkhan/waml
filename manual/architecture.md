# Compiler Architecture and PE64 Binary Format

Waml compiles `.waml` source files directly into native Windows x86-64 PE32+ executables in a single pass. The compiler itself (`waml.exe`, `242,176 bytes`) is written in FASM x86-64 assembly (`src/`) and requires no linker, C runtime, or external toolchain when building user programs.

![Waml v3.0 Compilation Pipeline](assets/compiler-pipeline.png)

## 1. Compilation Pipeline

`src/waml.asm` runs four sequential phases before writing the output executable:

1. Markup and schema pass (`src/html_parser.inc`)
   - Strips an optional UTF-8 BOM (`EF BB BF`) on line 1.
   - Parses `<window>`, `<dialog>`, `<daemon>`, `<service>`, `<console>`, `<menu>`, `<contextmenu>`, `<timer>`, `<import>`, `<script>`, layout containers (`<row>`, `<col>`, `<div>`, etc.), and all 26 UI control tags.
   - Validates every attribute against the 17-bit per-control capability bitmask (`ctrl_attr_caps` in `src/html_parser.inc`) after `<input type="...">` resolves the final control kind, emitting `E0207` on mismatches.
   - Stages any `embed:<path>` asset into `embed_buf` (up to 16 files, 2 MB total) and rewrites its `.rdata` string to `embed:#101`..`embed:#116`.
   - Captures `{{var}}` bindings in `bind_table` and computes optional auto-layout coordinates (`x`, `y`, `w`, `h`).

2. Script compilation, type checking, and optimization (`src/lexer.inc`, `src/parser.inc`, `src/struct_canvas_parser.inc`, `src/json_http_parser.inc`, `src/task_arena_parser.inc`)
   - Lexes each imported module, `<script>` block, and inline event handler with exact byte-offset source spans (`TOK_SIZE = 40`).
   - Enforces static types (`int`, `float`, `string`, `bool`, `array`, `T[]`, `Task[]`, `map`, `ptr`, nominal `struct`) and non-null defaults (`T?`, `??`, `E0315`, `E0316`).
   - Lowers statements directly to RIP-relative x86-64 machine code in `text_buf`, recording compact 8-byte `(text_off, line)` entries in `linetab_buf` for crash traces.
   - Runs compile-time constant folding, algebraic strength reduction, and McKeeman peephole optimizations inline during code emission.
   - Emits Win32 glue routines: `RT_CREATE_CONTROLS`, `RT_CREATE_MENUS`, `RT_CREATE_ACCEL`, `RT_DISPATCH_CMD`, `RT_DISPATCH_NOTIFY`, `RT_DISPATCH_HSCROLL`, `RT_DISPATCH_TIMER`, `RT_WIN_INIT`, `RT_DLG_CREATE_CTRLS`, and `RT_SYNC_BINDINGS`.

3. Static analysis and tree-shaken runtime emission (`src/diag.inc`, `src/runtime.inc`)
   - `run_static_analysis` checks for undefined functions (`E0303`), unused variables/functions (`W0103`, `W0104`), out-of-bounds or zero-sized controls (`W0101`, `W0102`), buttons without `onclick` (`W0106`), variable/control shadowing (`W0108`), duplicate `<window>` tags (`W0109`), and static `uac="admin"` (`W0110`).
   - If `--check --json` is active, `dump_json_report` writes structured JSON and exits without touching disk.
   - Otherwise, `emit_runtime_code` emits core Win32 startup code and inspects `rt_used[0..255]` (Debray et al. 2000) to include only the optional subsystems the program actually calls (`db.*`, `str.*`, `json.*`, `http.*`, `task.*`, `arena.*`, `os.*`, `dark`, `gfx`, `float`, `dialog`, `uac`, `daemon`).

4. PE64 emission and fixup resolution (`src/pe_emit.inc`)
   - Builds the Import Directory Table (IDT), Import Lookup Table (ILT), and Import Address Table (IAT) for 155 APIs across 8 Windows system DLLs.
   - Patches every `FIX_IAT`, `FIX_RDATA`, `FIX_DATA`, `FIX_TEXT`, `FIX_FUNC`, and `FIX_RT` entry with exact RIP-relative 32-bit displacements.
   - Builds the 3-level `.rsrc` resource tree in strict ascending numeric type order (`3`, `10`, `14`, `16`, `24`).
   - Writes the PE32+ headers, real Unix `TimeDateStamp`, base `.reloc` section, security flags, and RFC 1071 PE32+ `CheckSum`.

---

## 2. Compile-Time Optimizations

### Constant Folding and Strength Reduction (`src/parser.inc`)

Waml tracks compile-time integer constants (`last_expr_is_const`, `last_expr_cval`, `last_expr_cstart`) across primary literals, parenthesized expressions, unary `-`/`!`, and binary `+`, `-`, `*`, `/`, `%`:

| Pattern | Emitted Machine Code | Effect |
|---|---|---|
| `2 + 3 * 4`, `(100 - 20) / 4`, `-(-42)`, `!0` | Single `mov rax, imm` | Eliminates temp spills and runtime ALU ops |
| `x + 0`, `x - 0`, `x * 1` | 0 bytes (rewound to `lhs_end`) | Pure identity elimination |
| `x * 0` | `xor eax, eax` (after evaluating `x`) | Preserves side effects in `x`, avoids `imul` |
| `x * 2` .. `x * 64` (powers of two) | `shl rax, k` (4 bytes) | Replaces stack spill + `imul` |
| `x + imm32`, `x - imm32` | `add rax, imm32` / `sub rax, imm32` (6 bytes) | Eliminates stack spill and temp reload |

Function calls, member accesses, and indexing jump through `.done` in `parse_primary`, resetting `last_expr_is_const = 0` so non-constant sub-expressions cannot leak a stale constant state from an argument. Fold and strength-reduction totals are reported in `waml --check --json` under `stats.folds` and `stats.strengthReductions`.

### McKeeman Peephole Optimization (`src/codegen.inc`)

`emit_mov_rbp_reg` records the end offset, stack slot, and source register of the most recent local store (`peep_rbp_end`, `peep_rbp_off`, `peep_rbp_reg`). When the immediately following instruction reloads the same slot (`emit_mov_reg_rbp`):
- Same register: emits 0 bytes (store-reload elision).
- Different register: emits a 3-byte register-to-register `mov` instead of a memory load.
- Self-moves (`mov r, r`) are skipped in `emit_mov_reg_reg`.

### Debray Runtime Tree-Shaking (`src/runtime.inc`)

Every `emit_call_rt` and `emit_lea_rt` marks `rt_used[id] = 1`. Optional modules (`src/db_runtime.inc`, `src/str_runtime.inc`, `src/json_runtime.inc`, `src/http_runtime.inc`, `src/task_runtime.inc`, `src/arena_runtime.inc`, `src/os_runtime.inc`, `src/gfx_runtime.inc`, `src/float_runtime.inc`, `emit_dlg_runtime`, `emit_anchor_layout_runtime`) are emitted only if referenced. A minimal GUI window (`examples/hello.waml`) compiles to `25,088 bytes`; a full JSON + string suite (`examples/str_json_test.waml`) compiles to `47,616 bytes`.

---

## 3. Emitted PE64 Section Layout

Every generated executable uses 512-byte file alignment (`FileAlignment = 0x200`) and 4096-byte section alignment (`SectionAlignment = 0x1000`):

| Section | Characteristics | Contents |
|---|---|---|
| `.text` | `CODE \| EXECUTE \| READ` (`0x60000020`) | User functions, event handlers, Win32 glue, tree-shaken runtime |
| `.rdata` | `INITIALIZED \| READ` (`0x40000040`) | UTF-8 strings, compact PC-to-line table, IDT, ILT, IAT |
| `.data` | `INITIALIZED \| READ \| WRITE` (`0xC0000040`) | Fixed runtime globals (`0..78663`), `G_CTRL_TABLE`, scratch/wide rings, user globals (`>= 78664`) |
| `.rsrc` | `INITIALIZED \| READ` (`0x40000040`) | `RT_ICON` (3), `RT_RCDATA` (10), `RT_GROUP_ICON` (14), `RT_VERSION` (16), `RT_MANIFEST` (24) |
| `.reloc` | `INITIALIZED \| DISCARDABLE \| READ` (`0x42000040`) | Base relocation directory enabling 64-bit ASLR |

### Security Hardening Flags

- `DllCharacteristics = 0x8160`: `IMAGE_DLLCHARACTERISTICS_HIGH_ENTROPY_VA` (`0x0020`), `DYNAMIC_BASE` (`0x0040`), `NX_COMPAT` (`0x0100`), `TERMINAL_SERVER_AWARE` (`0x8000`).
- Read-only `.rdata` protects the IAT and constant strings after loader binding.
- `OptionalHeader.CheckSum` is computed via RFC 1071 16-bit carry-folded summation plus file size (`compute_pe_checksum` in `src/pe_emit.inc`).

### System DLL Import Table (155 APIs across 8 DLLs)

| DLL | Count | Key APIs |
|---|---:|---|
| `kernel32.dll` | 55 | Heap, TLS (`TlsAlloc`/`TlsGetValue`/`TlsSetValue`), `CreateThread`, `CreateProcessW`, `CreatePipe`, `FindResourceA`/`LoadResource`/`LockResource`/`SizeofResource`, `AddVectoredExceptionHandler`, `MultiByteToWideChar`/`WideCharToMultiByte` |
| `user32.dll` | 55 | Unicode `*W` windowing, `IsDialogMessageW`, `CreateAcceleratorTableW`/`TranslateAcceleratorW`, `BeginDeferWindowPos`/`DeferWindowPos`/`EndDeferWindowPos`, clipboard, `TrackPopupMenuEx`, `BeginPaint`/`DrawTextW` |
| `gdi32.dll` | 18 | ClearType `CreateFontA`, brushes, pens, off-screen `CreateCompatibleDC`/`CreateCompatibleBitmap`/`BitBlt`, shapes |
| `comctl32.dll` | 1 | `InitCommonControlsEx` (`ICC_*` `0xFFFF`) |
| `shell32.dll` | 9 | `ShellExecuteW`, `Shell_NotifyIconA`, `DragAcceptFiles`/`DragQueryFileW`/`DragFinish`, `CommandLineToArgvW`, folder/about dialogs |
| `comdlg32.dll` | 5 | Open/Save file, color, font, and print dialogs |
| `ole32.dll` | 2 | `CoTaskMemFree`, `CreateStreamOnHGlobal` |
| `advapi32.dll` | 10 | UAC token inspection (`OpenProcessToken`/`GetTokenInformation`) and Windows SCM service APIs |

Optional DLLs (`winsqlite3.dll`, `winhttp.dll`, `gdiplus.dll`, `dwmapi.dll`, `uxtheme.dll`) are loaded dynamically via `LoadLibraryA` + `GetProcAddress` only when those features are used, so basic apps carry no load-time dependency on them.

---

## 4. Source File Map

| File | Role |
|---|---|
| `src/waml.asm` | Entry point, CLI option parser, arena allocations, pipeline driver |
| `src/defs.inc` | Limits, struct offsets, token/keyword IDs, 17-bit attribute masks, 155 IAT indices, `.data` layout |
| `src/html_parser.inc` | HTML/UI parser, `<dialog>` & `{{...}}` capture, auto-layout, 17-bit `E0207` schema validator |
| `src/lexer.inc` | JS/TS lexer with 40-byte source-span tokens and float literal scanning |
| `src/parser.inc` | Recursive-descent parser, type/null checker, constant folder, `defer`, `for..of`, reactive `RT_SYNC_BINDINGS` |
| `src/struct_canvas_parser.inc` | `struct` definitions, `new T(...)` lowering, `<canvas>` & `Math.*` parser hooks |
| `src/json_http_parser.inc` | Parser bindings for `json.*` and `http.*` |
| `src/task_arena_parser.inc` | Parser bindings for `task.*`, `arena.*`, `env.*`, `fs.*`, `clipboard.*`, `process.*` |
| `src/codegen.inc` | x86-64 instruction encoder, fixup recorder, McKeeman peephole optimizer |
| `src/diag.inc` | Single-line diagnostic renderer, Levenshtein engine, static analyzer, `--debug` and `--check --json` dumpers |
| `src/runtime.inc` | Core Win32 startup, DPI v2, UTF-16LE conversion, dialogs, `<dialog>` runtime, PC-to-line crash handler, UAC, SCM |
| `src/map_runtime.inc` | O(1) open-addressed FNV-1a resizing hash map with tombstones |
| `src/str_runtime.inc` | Tree-shaken string methods (`trim`, case, `contains`, `indexOf`, `slice`, `replace`, `split`) |
| `src/json_runtime.inc` | Tree-shaken RFC 8259 JSON parser and serializer |
| `src/http_runtime.inc` | Tree-shaken WinHTTP HTTPS/HTTP client |
| `src/db_runtime.inc` | Tree-shaken `winsqlite3.dll` Room-style and prepared-statement wrapper |
| `src/task_runtime.inc` | Tree-shaken Win32 worker threads and `WM_APP + 1` UI marshaling |
| `src/arena_runtime.inc` | Tree-shaken Hoard/TLS 64 KB Hanson arenas and escape promotion |
| `src/os_runtime.inc` | Tree-shaken `env`, `fs`, `clipboard`, and `process` runtime |
| `src/gfx_runtime.inc` | Tree-shaken Windows 11 Dark Mode, GDI+ `<img>` (`embed:` stream + file), and double-buffered `<canvas>` |
| `src/float_runtime.inc` | Tree-shaken SSE2 binary64 formatting, parsing, and trigonometric kernels |
| `src/pe_emit.inc` | PE32+ emitter, `.ico` & `embed:` resource builder, `.rsrc` tree, `.reloc`, CheckSum |
