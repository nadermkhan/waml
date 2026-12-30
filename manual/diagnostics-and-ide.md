# Diagnostics, CLI Reference, Testing, and VS Code Integration

Waml treats compile-time diagnostics and IDE integration as a single compiler frontend (`src/diag.inc`). Terminal builds and the Visual Studio Code extension (`vscode-waml/`) both read directly from `waml.exe`.

---

## 1. Diagnostic Design

Waml formats every error and warning as a short, non-repetitive, single-line-focused report based on Barik et al. (2017, 2018), Becker et al. (2019), Denny et al. (2021), Marceau et al. (2011), and Kohn (2019):

```text
error[E0207]: unsupported attribute 'shield'
   --> app.waml:2:19
    |
  2 |   <label id="lbl" shield>Ready</label>
    |                   ^^^^^^ not supported on <label>
    |
    = help: shield is only valid on <button>
```

Key properties implemented in `src/diag.inc`:
- Single-line context window: prints only the offending source line with a token-aligned caret span (`^^^^^`), omitting surrounding lines that dilute attention on small errors.
- Exact module attribution: errors inside `import`ed modules resolve byte offsets against that module's own buffer and print `module_path.waml:line:col`, never the main file.
- Length-scaled Levenshtein suggestions (`sugg_init`): computes case-insensitive Wagner-Fischer edit distance in x86-64 with length-scaled thresholds (`len <= 1`: disabled, `2..3`: max distance 1, `4..6`: max distance 2, `>= 7`: max distance 3) to suppress noisy guesses like suggesting `ok` for `z`.
- Struct-scoped field suggestions (`suggest_struct_field`): when an unknown field is accessed on a `struct` variable, candidates come only from that struct's own fields, never unrelated DOM properties.

---

## 2. Complete Error Code Reference (31 Codes)

### Lexer Errors (`E0101`–`E0103`)

| Code | Title | Trigger |
|---|---|---|
| `E0101` | `unexpected character` | Invalid character outside a string literal or comment |
| `E0102` | `unterminated string literal` | String literal reaches end of line or EOF without a closing quote |
| `E0103` | `unterminated block comment` | `/*` comment reaches EOF without a closing `*/` |

### Markup and Schema Errors (`E0201`–`E0207`)

| Code | Title | Trigger |
|---|---|---|
| `E0201` | `unknown tag` | Unrecognized HTML/UI tag (triggers Levenshtein tag suggestion) |
| `E0202` | `unknown attribute` | Unrecognized attribute name on an element (triggers attribute suggestion) |
| `E0203` | `invalid integer attribute` | Non-integer value for numeric attributes (`x`, `y`, `w`, `h`, `width`, `height`, `ms`, `interval`) |
| `E0204` | `duplicate control id` | Two controls declare the same `id="..."` (includes first declaration line) |
| `E0205` | `unclosed tag` | Container tag (`<window>`, `<dialog>`, `<script>`, `<menu>`, etc.) missing its closing tag |
| `E0206` | `unsupported <input> type` | `<input type="...">` not in `{text, password, checkbox, radio, range, date, button}` |
| `E0207` | `unsupported attribute` | Known attribute applied to a control whose 17-bit capability mask forbids it (for example, `shield` on `<label>` or `placeholder` on `<button>`) |

### Script, Type, Null Safety, and Control Flow Errors (`E0301`–`E0318`)

| Code | Title | Trigger |
|---|---|---|
| `E0301` | `undefined identifier` | Variable or control ID not declared in local, global, or control scope |
| `E0302` | `cannot assign to const variable` | Reassignment to a `const` binding |
| `E0303` | `undefined function` | Function called in `<script>` or an event attribute but never defined |
| `E0304` | `wrong number of arguments` | Call to a user function, `extern`, or `new Struct(...)` with wrong argument count |
| `E0305` | `unknown property or method` / `unknown struct field` | Invalid member on a receiver or missing field on a nominal `struct` |
| `E0306` | `unsupported control member` | Calling a DOM property or method unsupported by that control kind (for example, `.fillRect()` on `<label>`, `.add()` on `<button>`, or `.text` on `<canvas>`) |
| `E0307` | `` `return` outside of function `` | `return` statement at top level |
| `E0308` | `syntax error` | Unexpected token or missing delimiter (`;`, `)`, `,`, `}`) |
| `E0309` | `division by zero` | Compile-time literal zero divisor in `/` or `%` |
| `E0310` | `invalid arithmetic on string` | Using `-`, `*`, `/`, or `%` on a `string` operand |
| `E0311` | `duplicate function definition` | Two functions with the same name in the same namespace |
| `E0312` | `type mismatch` | Assigning an incompatible type to a typed variable, `state`, or struct field |
| `E0313` | `argument type mismatch` | Passing an argument whose type disagrees with the parameter or struct field type |
| `E0314` | `return type mismatch` | Returned value disagrees with the function's declared return type |
| `E0315` | ``cannot assign `null` to non-nullable type`` | Assigning `null` to a non-nullable `T` binding |
| `E0316` | `nullable value used without null check` | Using a `T?` value in an operation without `??` unwrapping |
| `E0317` | `` `break` or `continue` outside of loop `` | `break` or `continue` used outside `while`, `for`, or `for..of` |
| `E0318` | ``invalid use of `defer` `` | `defer` used at top level or `return` placed inside a `defer` block |

### Module and Asset Errors (`E0401`–`E0403`)

| Code | Title | Trigger |
|---|---|---|
| `E0401` | `module not found` | File referenced in `import "..." as ns;` cannot be opened |
| `E0402` | `invalid icon file` | `.ico` file passed via `--icon` or `icon="..."` cannot be opened or has an invalid header |
| `E0403` | `embedded asset not found` | File referenced via `embed:<path>` cannot be read, or exceeds the 16-asset / 2 MB budget |

---

## 3. Complete Warning Code Reference (9 Codes)

Pass `--Werror` to treat all warnings as fatal errors, or `--no-warn` to silence warnings.

| Code | Title | Trigger |
|---|---|---|
| `W0101` | `control extends outside window bounds` | Explicit `x+w` or `y+h` exceeds the parent `<window>` client area |
| `W0102` | `control has non-positive size` | Control width or height is `<= 0` |
| `W0103` | `unused variable` | Declared variable is never read |
| `W0104` | `unused function` | User function defined in main file is never called |
| `W0106` | `button has no onclick handler` | `<button>` declared without `onclick="..."` |
| `W0107` | `unreachable code` | Statement appears immediately after `return` or `exit()` in the same block |
| `W0108` | `variable shadows control id` | Script variable shares its name with an HTML control `id` |
| `W0109` | `duplicate <window> element` | More than one `<window>` tag appears in the same file |
| `W0110` | `static uac="admin" elevates on every launch` | Encourages default `asInvoker` with `<button shield>` and `uac.elevate()` |

---

## 4. CLI Reference

```text
waml.exe [options] <source.waml> [-o <output.exe>]
```

Unknown `-` / `--` flags and unexpected extra positional arguments exit with a non-zero status code rather than silently becoming the output filename.

| Option | Effect |
|---|---|
| `-o <file>` | Output PE64 executable path (defaults to `<input_stem>.exe`) |
| `--cli` | Emit Console subsystem binary (`SUBSYSTEM_WINDOWS_CUI`) |
| `--daemon` | Emit headless GUI-subsystem background daemon |
| `--icon <file.ico>` | Embed custom Windows `.ico` (`RT_ICON` + `RT_GROUP_ICON` + window icon) |
| `--app <name>` | Set `ProductName`, `InternalName`, and Manifest identity name |
| `--ver <a.b.c.d>` | Set `FileVersion`, `ProductVersion`, and `VS_FIXEDFILEINFO` |
| `--author <name>` | Set `CompanyName` and `LegalCopyright` (empty by default if omitted) |
| `--desc <text>` | Set `FileDescription` and Manifest `<description>` |
| `--uac <level>` | Set manifest execution level: `asInvoker` (default), `highest`, or `admin` |
| `--check`, `-c` | Run full parse, type, null, and static analysis without emitting an `.exe` |
| `--json` | Emit machine-readable JSON metadata for IDEs and tooling (pairs with `--check`) |
| `--debug`, `-d` | Print control tree, symbol table, function table, and PE64 section RVAs |
| `--Werror` | Promote all warnings to errors and abort without emitting an `.exe` |
| `--no-warn` | Suppress warnings while still reporting errors |
| `--color` / `--no-color` | Force ANSI terminal color output on or off |
| `--about`, `--version`, `-v` | Print compiler version, summary, and author credit |

---

## 5. Compiler-Backed JSON Protocol (`--check --json`)

Running `waml.exe --check --json app.waml` prints a single JSON object containing diagnostics, controls (with exact 17-bit capability masks), structs, functions (including imported module namespaces), symbols (with inferred types, `elemType`, `structName`, `nullable`, and `scope`), and optimizer counters:

```json
{
  "ok": true,
  "file": "examples\\tier3_opt_test.waml",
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
}
```

---

## 6. VS Code Extension (`vscode-waml/`)

`vscode-waml/` is a zero-runtime-dependency Visual Studio Code extension powered by `waml.exe --check --json` (Erdweg et al. 2013):

- Live diagnostics: runs `waml.exe --no-color --check --json` on open, save, and debounced edits without writing temporary executables to disk.
- Quick Fix code actions: reads Waml's `suggestion` field from JSON diagnostics and offers one-click replacement edits.
- Schema-aware completions and hover: uses the compiler's own `controls[].caps` bitmask, `structs`, `functions` (including `import` namespaces), and inferred `symbols` so autocompletion matches `waml.exe` exactly.
- Build and Run commands: Compile (`Ctrl+Shift+B`), Build and Run (`F5`), and Inspect AST & PE64 Map (`--debug`).

Build and test the extension:

```powershell
cd vscode-waml
npm install
npm test
npm run package
code --install-extension waml-lang-3.0.0.vsix
```

---

## 7. Automated Test Suite (`build.ps1`)

Running `powershell -ExecutionPolicy Bypass -File build.ps1` executes the complete verification pipeline:

1. Assembles `waml.exe` with FASM (`-FasmPath`, `FASM_EXE`, `FASM_DIR`, or `PATH`).
2. Assembles and runs `tests/unit_lifecycle_test.asm` (39 pure FASM x86-64 assembly unit tests covering lifecycle dispatch, veto rules, Levenshtein length scaling, attribute bitmasks, and runtime primitives).
3. Compiles all 35 `.waml` example apps and tests under `--Werror`.
4. Executes 13 CLI test suites (types, modules, strings, JSON, SQLite3, floats, structs, `defer`, `for..of`, `break`/`continue`, OS essentials, TLS arenas, memory/hash-map regressions, optimizer correctness).
5. Executes 8 Win32 GUI, daemon, embedded asset, modal `<dialog>`, reactive `state`, and Dark Mode/GDI+ E2E tests plus a live >10 KB multi-byte UTF-8 `<textarea>` round-trip test.
6. Verifies live ASLR-safe PC-to-line crash reporting (`waml crash: exception 0xC0000005 at tier2_crash_test.waml:6`).
7. Spawns a local loopback HTTP listener and runs 9/9 live WinHTTP E2E tests.
8. Runs 11 negative compiler, CLI, JSON schema, and optimizer regression checks (verifying `E0207`, `E0306`, `E0315`, `E0316`, `E0317`, `E0318`, `E0403`, unknown flag rejection, default empty `--author`, and >16 CLI arguments).
