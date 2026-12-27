# Wintape

**Wintape v2.0** — created by **Nader Mahbub Khan** — is a beginner-friendly **HTML + JavaScript/TypeScript-like** programming language for building **native Windows Win32 desktop applications**, powered by a compiler written entirely in **FASM x86-64 assembly**.

`wintape.exe` (~87 KB) compiles `.wt` files **directly into standalone native Windows x86-64 PE64 `.exe` binaries (~15–23 KB)** with zero external tools (no webview, no Electron, no linker, no runtime DLLs).

Every compiled Wintape binary ships by default with:
- **Common Controls v6** (all 16 `ICC_*` class groups via embedded `RT_MANIFEST` + `InitCommonControlsEx(0xFFFF)` + DPI-scaled ClearType Segoe UI)
- **Per-Monitor DPI Awareness v2** (via embedded `PerMonitorV2` manifest + runtime `SetProcessDpiAwarenessContext(-4)` + automatic `WM_DPICHANGED` live rescaling of window, font, and all child controls)
- **Optional Auto-Layout** (explicit `x`/`y`/`w`/`h` remain supported, or omit them for automatic vertical stacking and `<row>`/`<col>` containers)
- **Static Type Safety & Compile-Time Null Safety** (`int`, `string`, `bool`, `array`, `map`, `ptr`, nullable `T?`, and null-coalescing `??`)
- **Modules, Dynamic Arrays, String-Keyed Maps & Native Memory Module** (`import`, `[...]`, `{}`, `mem.alloc`/`free`/`copy`/`read8`/`write8`/`read64`/`write64`/`allocs`)

---

## Quick Start

### Hello World (`examples/hello.wt`)
```html
<window title="Hello Wintape" width=380 height=150>
  <label id="info" x=20 y=22 w=340 h=24>Welcome to Wintape — HTML & JS compiled to native Win32!</label>
  <button x=20 y=64 w=150 h=34 onclick="sayHi()">Say Hello</button>
  <button x=190 y=64 w=150 h=34 onclick="close()">Quit</button>
</window>

<script>
  function sayHi() {
    alert("Hello from native x86-64 Win32!", "Wintape");
    info.text = "Clicked! Common Controls v6 + DPI v2 active.";
  }
</script>
```

### Build & Run
```powershell
# Assemble wintape.exe (FASM x86-64), compile all examples, and run tests
powershell -ExecutionPolicy Bypass -File build.ps1

# Compile any .wt file directly into a native Win64 .exe
.\wintape.exe examples\showcase.wt -o build\showcase.exe
.\build\showcase.exe
```

### CLI Options & Debugging Flags
```text
wintape.exe [options] <source.wt> [-o <output.exe>]
```
| Flag | Description |
|---|---|
| `-o <file>` | Output PE64 executable path (default: replaces `.wt` with `.exe`) |
| `--cli` | Emit Console subsystem executable (default: GUI) |
| `--check`, `-c` | Run full compile-time safety, type, and warning analysis without emitting a binary |
| `--debug`, `-d` | Dump Control Tree, Symbol Table (`int`/`string`/`bool`/`array`/`map`/`ptr` + `?` nullable, `const`, `.data` RVA/`[rbp-off]`, read counts), Function Table (params, `.text` RVA, call counts), and PE64 Section Memory Map |
| `--Werror` | Promote all warnings to errors (zero-tolerance strict build; aborts without emitting `.exe`) |
| `--no-warn` | Suppress warnings (errors still reported) |
| `--color` / `--no-color` | Force ANSI color output on/off (auto-detected via `GetConsoleMode` / `ENABLE_VIRTUAL_TERMINAL_PROCESSING`) |
| `--about`, `--version`, `-v` | Display compiler version, feature summary, and author credits (**Nader Mahbub Khan**) |

---

## HTML Components Reference (All 24 Win32 & ComCtl v6 Widgets + Auto-Layout)

Coordinates (`x`, `y`, `w`/`width`, `h`/`height`) are **completely optional**:
- **Auto-Layout (zero coordinates)**: Omit `x` and `y` and Wintape automatically stacks controls vertically with 96-DPI-scaled padding and full-width sizing. Wrap controls in `<row>` / `<hstack>` for horizontal placement or `<col>` / `<vstack>` for vertical groups (see [examples/autolayout.wt](file:///c:/Users/NiO/Desktop/wintape/examples/autolayout.wt)).
- **Explicit Coordinates**: Supply `x`, `y`, `w`/`width`, `h`/`height` whenever pixel-accurate placement is desired (all values are logical 96-DPI pixels and scale automatically per monitor).

Both self-closing (`<button text="OK" />`) and open/close (`<button>OK</button>`) syntax work, and quoted or unquoted numbers (`x=20` or `x="20"`) are both accepted.

### Standard Controls
| HTML Tag | Aliases | Win32 Control | Common Attributes |
|---|---|---|---|
| `<window>` | — | Main native window | `title`, `width`/`w`, `height`/`h`, `resizable` / `resizable="true"` (default: non-resizable), `onload` |
| `<label>` | `<p>`, `<span>` | `STATIC` text label | `id`, `text` or inner text, `x`, `y`, `w`, `h` |
| `<button>` | `<btn>`, `<input type="button">` | `BUTTON` push button | `id`, `text` or inner text, `onclick`, `tip` |
| `<input>` | — | Single-line `EDIT` | `id`, `value`, `type="text\|password\|checkbox\|radio\|range\|date"`, `tip` |
| `<password>` | `<input type="password">` | Password `EDIT` | `id`, `value`, `x`, `y`, `w`, `h` |
| `<textarea>` | `<memo>` | Multiline scrollable `EDIT` | `id`, `value` or inner text, `x`, `y`, `w`, `h` |
| `<checkbox>` | `<input type="checkbox">` | `BUTTON` checkbox | `id`, `checked`, `onchange`, inner text |
| `<radio>` | `<input type="radio">` | `BUTTON` radio button | `id`, `checked`, `onclick`, inner text |
| `<group>` | `<fieldset>` | `BUTTON` group box | `title` or inner text, `x`, `y`, `w`, `h` |
| `<hr>` | `<divider>` | Etched horizontal line | `x`, `y`, `w`, `h` |
| `<select>` | `<dropdown>` | `COMBOBOX` dropdown | `id`, `value` (selected index), `onchange`, child `<option>` tags |
| `<listbox>` | `<list>` | `LISTBOX` | `id`, `onchange`, child `<option>` tags |
| `<scrollbar>` | `<scroll>` | `SCROLLBAR` (0–100) | `id`, `value`, `onchange` |

### Common Controls v6 (`comctl32.dll`)
| HTML Tag | Aliases | Win32 Control | Common Attributes |
|---|---|---|---|
| `<progress>` | `<bar>` | `msctls_progress32` (0–100) | `id`, `value`, `x`, `y`, `w`, `h` |
| `<slider>` | `<range>`, `<input type="range">` | `msctls_trackbar32` (0–100) | `id`, `value`, `onchange`, `tip` |
| `<statusbar>` | `<status>` | `msctls_statusbar32` | `id`, `text` (auto-docks bottom & resizes on `WM_SIZE`) |
| `<tabs>` | `<tab>` | `SysTabControl32` | `id`, `onchange`, child `<option>` tags |
| `<spinner>` | `<spin>` | `msctls_updown32` (0–1000) | `id`, `value` (auto-buddies to preceding `<input>`) |
| `<datepicker>` | `<date>`, `<input type="date">` | `SysDateTimePick32` | `id`, `onchange` |
| `<calendar>` | `<cal>` | `SysMonthCal32` | `id`, `onchange` |
| `<tree>` | `<treeview>` | `SysTreeView32` | `id`, `onchange`, child `<option>` tags |
| `<table>` | `<listview>`, `<grid>` | `SysListView32` | `id`, `onchange`, child `<option>` tags |
| `<a>` | `<link>` | `SysLink` hyperlink | `id`, `onclick`, inner text (auto-wrapped in `<a href="#">`) |
| `<ip>` | `<ipinput>` | `SysIPAddress32` | `id`, `value="127.0.0.1"` |
| `<hotkey>` | `<shortcut>` | `msctls_hotkey32` | `id`, `value` |

### Menus, Timers & Tooltips
- **Menu bar**:
  ```html
  <menu title="&File">
    <item title="&Open..." onclick="doOpen()" />
    <hr />
    <item title="E&xit" onclick="close()" />
  </menu>
  ```
- **Timer**: `<timer ms=1000 ontick="onTick()" />`
- **Tooltip**: Add `tip="Helpful text"` on any HTML tag (or call `myBtn.tip("...")` in `<script>`).
- **Declarative `<option>` children**: Supported inside `<select>`, `<listbox>`, `<tabs>`, `<tree>`, and `<table>`.

---

## JavaScript `<script>` Reference

### DOM-Style Control Access
Every HTML control with `id="myId"` is directly accessible by name in `<script>` and inline `onclick`/`onchange` attributes:
- **Properties**:
  - `myLabel.text = "Hello";` / `myInput.value` / `myProgress.value = 75;` / `myIp.value = "127.0.0.1";`
  - `myCheck.checked` (`true`/`false` or `1`/`0`)
  - `mySelect.index` / `myList.index` / `myTabs.index` / `myTable.index` (`-1` if none selected)
  - `window.title = "My App - Saved";` (or `document.title = ...`)
  - `myStr.length` / `myInput.value.length`
- **Methods**:
  - `myList.add("Item")` (works on `<listbox>`, `<select>`, `<tabs>`, `<tree>`, `<table>`)
  - `myList.remove(index)` / `myList.clear()`
  - `myCtrl.show()` / `myCtrl.hide()` / `myCtrl.enable()` / `myCtrl.disable()` / `myCtrl.focus()` / `myCtrl.tip("Hint")`

### Built-in JS Functions
- **Dialogs**: `alert(msg [, title])`, `confirm(msg [, title])`, `openFile()`, `saveFile()`, `pickColor()`
- **Files & OS**: `readFile(path)`, `writeFile(path, text)`, `openUrl(url)`, `beep()`, `close()`, `exit([code])`, `stopTimer([id])`
- **Console & Utilities**: `console.log(x)`, `Number(s)` / `parseInt(s)`, `String(n)`, `Math.random(max)`, `Date.now()`

### Language Features, Static Types, Null Safety, Modules & Collections (v2.0)
- **Static Types (Optional TypeScript-Style Annotations + Inference)**: `int` (alias `number`, `i64`), `string` (`str`), `bool` (`boolean`), `array` (`arr`), `map` (`dict`), `ptr`. Checked at compile time on `let`/`var`/`const`, reassignments, typed function parameters, and typed return values.
  ```js
  function greet(who: string): string {
    return "Hello, " + who + "!";
  }
  let count: int = 0;
  ```
- **Compile-Time Null Safety**:
  - Assigning `null` to a non-nullable variable or parameter is rejected at compile time (`E0315`).
  - Mark nullable types explicitly with `?` (e.g., `let nick: string? = null;`, `function safeDiv(a: int, b: int): int?`).
  - Directly dereferencing a nullable value (`.length`, `[i]`, `-`, `*`, `/`, `%`, or passing to a non-nullable parameter) is rejected at compile time (`E0316`).
  - Unwrap safely with the null-coalescing operator `??` (`let name: string = nick ?? "Guest";`) or guard with `== null` / `!= null`.
- **Modules**: Import reusable `.wt` files using `import "math_mod.wt";` inside `<script>` or `<import src="math_mod.wt" />` in HTML (automatic relative path resolution, cycle/duplicate deduplication, and `E0401` on missing files).
- **Dynamic Arrays** (Win32 `ProcessHeap`-backed with automatic 2x growth):
  - `let nums: array = [10, 20, 30];`
  - `nums[i]`, `nums[i] = val`, `nums.push(val)`, `nums.pop()`, `nums.length`, `nums.clear()`
- **String-Keyed Maps** (Win32 `ProcessHeap`-backed):
  - `let scores: map = {};`
  - `scores.set("alice", 100)`, `scores.get("alice")`, `scores.has("alice")`, `scores.delete("alice")`, `scores.size`, `scores.clear()`
- **Memory Module** (safe tracked `ProcessHeap` access):
  - `let p: ptr = mem.alloc(64);`
  - `mem.write8(p, off, byte)`, `mem.read8(p, off)`, `mem.write64(p, off, val)`, `mem.read64(p, off)`
  - `mem.copy(dst, src, len)`, `mem.free(p)`, `mem.allocs()` (live allocation counter)
- **Operators & Control Flow**: `+`, `-`, `*`, `/`, `%`, `=`, `+=`, `-=`, `*=`, `++`, `--`, `==`, `===`, `!=`, `!==`, `<`, `<=`, `>`, `>=`, `&&`, `||`, `??`, `!`, `&`, `|`, `^`, `if`/`else if`/`else`, `while`, `for`, `function`/`return`.
- **Comments**: `<!-- HTML -->`, `// line`, and `/* block */`.

---

## Compile-Time Diagnostics, Static Safety & Debugging

Wintape ships a dedicated compile-time diagnostic and static analysis engine ([src/diag.inc](file:///c:/Users/NiO/Desktop/wintape/src/diag.inc)) written in FASM x86-64 assembly. Every diagnostic follows a **Toulmin-structured explanation layout** (Claim + Location & Multi-Line Context + Exact Caret Span + Note/Warrant + Actionable Resolution/Help) with **ANSI color highlighting** and an in-compiler **Levenshtein edit-distance engine** for `"did you mean '...'?"` typo recovery.

Compilation collects multiple diagnostics in one pass and **never writes a broken executable** if any error occurs (or if any warning occurs under `--Werror`).

### Example Diagnostic Output
```text
error[E0301]: undefined variable or control 'statuz'
   --> app.wt:9:3
    |
  8 |   LIMIT = 200;
  9 |   statuz.text = "Oops";
    |   ^^^^^^ not found in this scope
 10 |   p.innerText = "Bad prop";
    |
    = note: declare variables with let/var/const, or give HTML elements an id="..." attribute.
    = help: did you mean 'status'?
```

### Error Code Reference
| Code | Category | What It Catches |
|---|---|---|
| `E0101` | Lexer | Unexpected character in JavaScript |
| `E0102` | Lexer | Unterminated string literal (points to opening quote) |
| `E0103` | Lexer | Unterminated `/* ... */` block comment |
| `E0201` | HTML | Unknown HTML tag inside `<window>` (with Levenshtein suggestion) |
| `E0202` | HTML | Unknown HTML attribute (with Levenshtein suggestion) |
| `E0203` | HTML | Invalid non-integer coordinate/size/numeric attribute value |
| `E0204` | HTML | Duplicate control `id="..."` (cites original declaration line) |
| `E0205` | HTML | Unclosed `<window>` or `<script>` tag (cites opening line) |
| `E0206` | HTML | Unsupported `<input type="...">` value (with Levenshtein suggestion) |
| `E0301` | JS / DOM | Undefined variable or HTML control (suggests closest var or control `id`) |
| `E0302` | JS Safety | Reassignment (`=`, `+=`, `-=`, `*=`, `++`, `--`) to a `const` variable (cites `const` line) |
| `E0303` | JS / Calls | Call to undefined function (suggests closest user function or JS built-in) |
| `E0304` | JS / Calls | Argument count mismatch against function definition (cites signature line) |
| `E0305` | DOM | Unknown property or method `.foo` (with Levenshtein suggestion) |
| `E0306` | DOM Safety | Container method (`.add()`) called on a non-container control |
| `E0307` | JS Safety | `return` statement used outside of a `function` |
| `E0308` | Parser | Syntax error with exact source span |
| `E0309` | Math Safety | Division or modulo by literal `0` caught at compile time |
| `E0310` | Type Safety | String operand used with numeric `-`, `*`, `/`, or `%` |
| `E0311` | JS | Duplicate `function` definition (cites original definition line) |
| `E0312` | Type Safety | Type mismatch in declaration or assignment (`: int`, `: string`, `: bool`, `: array`, `: map`, `: ptr`) |
| `E0313` | Type Safety | Argument type mismatch against typed function parameter |
| `E0314` | Type Safety | Return value type mismatch against declared function return type |
| `E0315` | Null Safety | Assigning `null` to a non-nullable variable, parameter, or return type |
| `E0316` | Null Safety | Unsafe use/dereference of a nullable (`T?`) value without unwrapping via `??` |
| `E0401` | Modules | Imported module file not found (`import "..."` or `<import src="..." />`) |

### Warning Code Reference
| Code | What It Checks |
|---|---|
| `W0101` | UI control rectangle extends outside `<window width=... height=...>` or uses negative coordinates |
| `W0102` | UI control has zero or negative `w` or `h` |
| `W0103` | Unused variable (declared but never read) |
| `W0104` | Unused function (defined in `<script>` but never called) |
| `W0106` | `<button>` has no `onclick` handler |
| `W0107` | Unreachable statement after `return` inside a block |
| `W0108` | JS variable shadows an HTML control `id` (cites control line) |
| `W0109` | Multiple `<window>` elements declared in one file |

---

## Research Foundation & References

Wintape's diagnostic formatting, cognitive-load reduction, plain-language phrasing, exact highlight spans, and typo-recovery engine are grounded in peer-reviewed compiler usability and programming-language research:

1. **Titus Barik, Denae Ford, Emerson Murphy-Hill, and Chris Parnin (2018).** *"How Should Compilers Explain Problems to Developers?"* Proceedings of the 26th ACM Joint Meeting on European Software Engineering Conference and Symposium on the Foundations of Software Engineering (**ESEC/FSE 2018**). — Basis for Wintape's Toulmin-structured diagnostics (Claim, Data/Evidence, Warrant `= note:`, and Resolution `= help:`).
2. **Titus Barik, Justin Smith, Kevin Lubick, Elisabeth Holmes, Jing Feng, Emerson Murphy-Hill, and Chris Parnin (2017).** *"Do Developers Read Compiler Error Messages?"* Proceedings of the 39th International Conference on Software Engineering (**ICSE 2017**). — Motivated Wintape's low-cognitive-load visual layout, color hierarchy, and concise context windows.
3. **Brett A. Becker, Paul Denny, Raymond Pettit, Durell Bouchard, Dennis J. Bouvier, Brian Harrington, Amir Kamil, Amey Karkare, Chris McDonald, Peter-Michael Osera, Janice L. Pearce, and James Prather (2019).** *"Compiler Error Messages Considered Unhelpful: The Landscape of Text-Based Programming Error Message Research."* Proceedings of the Working Group Reports on Innovation and Technology in Computer Science Education (**ITiCSE-WGR 2019**). — Guided beginner-accessible vocabulary and elimination of opaque internal parser jargon.
4. **V. Javier Traver (2010).** *"On Compiler Error Messages: What They Say and What They Mean."* *Advances in Human-Computer Interaction*, Vol. 2010, Article ID 602570, DOI: `10.1155/2010/602570`. — Guided bridging symptom-vs-cause gaps (citing original `const` / duplicate `id` / function definition lines and unclosed tag origins).
5. **Guillaume Marceau, Kathi Fisler, and Shriram Krishnamurthi (2011).** *"Measuring the Effectiveness of Error Messages Designed for Novice Programmers."* Proceedings of the 42nd ACM Technical Symposium on Computer Science Education (**SIGCSE 2011**, Best Paper Award). — Guided exact byte-offset highlight spans (`^^^^`) aligned to the user's HTML+JS constructs rather than raw token offsets.
6. **Vladimir I. Levenshtein (1966).** *"Binary Codes Capable of Correcting Deletions, Insertions, and Reversals."* *Soviet Physics Doklady*, 10(8), 707–710. — Basis for the Wagner–Fischer dynamic-programming edit-distance engine implemented in x86-64 assembly (`src/diag.inc`) powering `"did you mean '...'?"` recovery across tags, attributes, input types, variables, controls, DOM properties/methods, and functions.

---

## Project Layout

```text
wintape/
  src/
    wintape.asm      # FASM x86-64 compiler entry point, CLI flags, file I/O
    defs.inc         # Token/span structs, 24 control kinds, target .data & PE64 constants
    diag.inc         # Toulmin diagnostic renderer, ANSI VT100, Levenshtein engine, static analyzer & --debug dumper
    html_parser.inc  # HTML tag/attribute parser with compile-time validation & recovery
    lexer.inc        # JavaScript tokenizer with exact byte-offset spans & lexer diagnostics
    codegen.inc      # Direct x86-64 machine-code & RIP-relative fixup emitters
    runtime.inc      # Target Win32 runtime (ComCtl v6, DPI v2, WndProc, dialogs, helpers)
    parser.inc       # JS parser, type/const/arity/DOM safety checks & Win32 glue emitter
    pe_emit.inc      # Standalone PE64 builder (.text, .rdata/IAT, .data, .rsrc manifest)
  examples/
    hello.wt         # Minimal HTML + JS Win32 app
    counter.wt       # Interactive counter, greeter & progress bar
    todo.wt          # To-do list manager with listbox, checkbox & live timer
    notepad.wt       # Mini notepad with menu bar, file dialogs & textarea
    showcase.wt      # All 24 Win32/ComCtl v6 controls + menus + tooltips + dialogs
    cli_test.wt      # Native CLI JavaScript test suite
    math_mod.wt      # Reusable typed Wintape v2.0 module
    autolayout.wt    # Zero-coordinate auto-layout GUI demo using <row>, modules & null safety
    v2_test.wt       # Native CLI test suite for v2.0 types, null safety, modules, arrays, maps & mem
  build.ps1          # Assembles wintape.exe, compiles all examples (--Werror) & runs tests
```

---

## Author & Credits

- **Created & Designed by:** **Nader Mahbub Khan**
- Run `.\wintape.exe --about` to view compiler version and author credits directly from the binary.
