# waml

**waml v3.0** — created by **Nader Mahbub Khan** — is a beginner-friendly **pure HTML + JavaScript/TypeScript-like** programming language for building **production Unicode native Windows Win32 desktop applications, daemons, and SCM services**, powered by a compiler written entirely in **FASM x86-64 assembly**.

`waml.exe` (~125 KB) compiles `.waml` files **directly into standalone production Windows x86-64 PE64 `.exe` binaries (~27–39 KB)** with zero external tools (no webview, no Electron, no linker, no runtime DLLs).

Every compiled waml binary ships by default with:
- **Full UTF-16LE Unicode (`*W`) Win32 GUI & UTF-8 CLI**: Native `CreateWindowExW`, `RegisterClassExW`, `SetWindowTextW`, `GetWindowTextW`, `MessageBoxW`, `SendMessageW`, `AppendMenuW`, `ShellExecuteW`, `ShellAboutW`, `CreateFileW`, and `SetConsoleOutputCP(65001)` — renders Bangla (`বাংলা`), CJK (`日本語`), Arabic, accented scripts, em-dashes (`—`), and Unicode paths natively
- **Dynamic Heap-Backed Strings & Arbitrary-Size File I/O**: Unlimited string length (`HeapAlloc`-backed variables & concatenation) and `GetFileSizeEx`-backed `readFile()` with no 4 KB cap
- **Win64 Vectored Runtime Crash Reporter**: Registers `AddVectoredExceptionHandler` in every binary to intercept fatal hardware faults (`0xC0000005`, etc.) and report them cleanly via console or native `MessageBoxW`
- **Production PE64 Hardening**: ASLR (`DYNAMIC_BASE`), High-Entropy 64-bit VA (`HIGH_ENTROPY_VA`), DEP/NX (`NX_COMPAT`), Terminal Server Aware, strictly read-only `.rdata`, `.reloc` section, real UTC `TimeDateStamp`, valid Windows `MapFileAndCheckSum`-verified PE32+ CheckSum, embedded `RT_VERSION` (`VS_VERSION_INFO`), and custom `RT_ICON`/`RT_GROUP_ICON`
- **Common Controls v6** (all 16 `ICC_*` class groups via embedded `RT_MANIFEST` + `InitCommonControlsEx(0xFFFF)` + DPI-scaled ClearType Segoe UI)
- **Per-Monitor DPI Awareness v2** (via embedded `PerMonitorV2` manifest + runtime `SetProcessDpiAwarenessContext(-4)` + automatic `WM_DPICHANGED` live rescaling of window, font, and all child controls)
- **True Coordinate-Free HTML Auto-Layout** (`x`, `y`, `w`, `h`, `width`, `height` are all optional — use `<div>`, `<section>`, `<form>`, `<row>`, `<col>`, `<br>` or mix with explicit coordinates whenever desired)
- **Full Native Win32 Dialog Suite**: `alert`, `info`, `warn`, `error`, `confirm`, `confirmCancel`, `retryCancel`, `msgBox`, native modal `prompt`, `openFile`, `saveFile`, `pickFolder`, `pickColor`, `pickFont`, `printDialog`, `aboutDialog`
- **Native C FFI**: Declarative type-checked `extern "dll.dll" function ... [as "CExport"];` trampolines + dynamic `ffi.open`/`sym`/`call`/`cstr`/`close`
- **Windows Daemons, SCM Services & UAC Elevation (Research-Backed Least Privilege)**: Headless `<daemon>` processes (named-mutex single-instance guard, System Tray icon + native notifications, atomic kernel-append logs), native Windows SCM `<service>` binaries (`StartServiceCtrlDispatcherA` with automatic standalone dev fallback + `daemon.install`/`uninstall`), manifest `<trustInfo>` UAC levels (`asInvoker`/`highest`/`admin` + `W0110` least-privilege warning), `<button shield>` (`BCM_SETSHIELD`), and on-demand `uac.isElevated()`/`uac.elevate()`/`uac.runAs()`
- **Static Type Safety, Compile-Time Null Safety & Namespaced Modules**: `int`, `string`, `bool`, `array`, `map`, `ptr`, nullable `T?`, `??`, `import "mod.waml" as ns;`, dynamic arrays, maps, and tracked `mem.*` module

---

## Quick Start

### Hello World (`examples/hello.waml`)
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

### Build & Run
```powershell
# Assemble waml.exe (FASM x86-64), compile all examples, and run tests
powershell -ExecutionPolicy Bypass -File build.ps1

# Compile any .waml file directly into a native Win64 .exe
.\waml.exe examples\showcase.waml -o build\showcase.exe
.\build\showcase.exe
```

### CLI Options & Debugging Flags
```text
waml.exe [options] <source.waml> [-o <output.exe>]
```
| Flag | Description |
|---|---|
| `-o <file>` | Output PE64 executable path (default: replaces `.waml` with `.exe`) |
| `--cli` | Emit Console subsystem executable (default: GUI) |
| `--icon <file.ico>` | Embed custom Windows `.ico` icon (`RT_ICON` + `RT_GROUP_ICON` + `WNDCLASSEX.hIcon`/`hIconSm`) |
| `--app <name>` | Set PE `ProductName`, `InternalName`, and Manifest identity name |
| `--ver <a.b.c.d>` | Set PE `FileVersion`, `ProductVersion`, `VS_FIXEDFILEINFO`, and Manifest version |
| `--author <name>` | Set PE `CompanyName` and `LegalCopyright` |
| `--desc <text>` | Set PE `FileDescription` and Manifest `<description>` |
| `--uac <level>` | Set UAC manifest execution level: `asInvoker` (default), `highest`, or `admin` (`requireAdministrator`) |
| `--daemon` | Emit headless background daemon (GUI subsystem, zero console window) |
| `--check`, `-c` | Run full compile-time safety, type, and warning analysis without emitting a binary |
| `--debug`, `-d` | Dump Control Tree, Symbol Table (`int`/`string`/`bool`/`array`/`map`/`ptr` + `?` nullable, `const`, `.data` RVA/`[rbp-off]`, read counts), Function Table (params, `.text` RVA, call counts), and PE64 Section Memory Map |
| `--Werror` | Promote all warnings to errors (zero-tolerance strict build; aborts without emitting `.exe`) |
| `--no-warn` | Suppress warnings (errors still reported) |
| `--color` / `--no-color` | Force ANSI color output on/off (auto-detected via `GetConsoleMode` / `ENABLE_VIRTUAL_TERMINAL_PROCESSING`) |
| `--about`, `--version`, `-v` | Display compiler version, feature summary, and author credits (**Nader Mahbub Khan**) |

---

## HTML Components Reference (All 24 Win32 & ComCtl v6 Widgets + Pure HTML Auto-Layout)

All coordinates (`x`, `y`, `w`/`width`, `h`/`height`) — including `<window>` `width` and `height` — are **completely optional**:
- **Pure Coordinate-Free HTML**: Omit `x`, `y`, `w`, `h`, and even `<window height=...>` — waml automatically stacks controls vertically, auto-fits window height, and supports standard HTML layout containers (`<div>`, `<section>`, `<form>`, `<main>`, `<header>`, `<footer>`, `<row>`/`<hstack>`, `<col>`/`<vstack>`, and `<br />`). See [examples/production_app.waml](file:///c:/Users/NiO/Desktop/waml/examples/production_app.waml).
- **Explicit or Partial Coordinates**: Supply any combination of `x`, `y`, `w`/`width`, `h`/`height` whenever pixel-accurate placement is desired (all values are logical 96-DPI pixels and scale automatically per monitor).

Both self-closing (`<button text="OK" />`) and open/close (`<button>OK</button>`) syntax work, and quoted or unquoted numbers (`x=20` or `x="20"`) are both accepted.

### Standard Controls
| HTML Tag | Aliases | Win32 Control | Common Attributes |
|---|---|---|---|
| `<window>` | — | Main native window | `title`, `width`/`w`, `height`/`h` (optional auto-fit), `resizable` / `resizable="true"` (default: non-resizable), `uac="asInvoker\|highest\|admin"`, `icon`, `app`/`name`, `version`/`ver`, `author`/`company`, `description`/`desc`, `onload` |
| `<daemon>` | — | Headless background daemon | `name`, `interval`/`ms`, `ontick`, `tray`, `uac`, `icon`, `app`, `version`, `author`, `description` |
| `<service>` | — | Native Windows SCM Service | `name`, `interval`/`ms`, `ontick`, `uac`, `icon`, `app`, `version`, `author`, `description` |
| `<label>` | `<p>`, `<span>` | `STATIC` text label | `id`, `text` or inner text, `x`, `y`, `w`, `h` |
| `<button>` | `<btn>`, `<input type="button">` | `BUTTON` push button | `id`, `text` or inner text, `shield` (native UAC shield), `onclick`, `tip` |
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

### Built-in JS Functions & Complete Win32 Dialog Suite
- **Alerts & Confirmations**:
  - `alert(msg [, title])` / `info(msg [, title])` — Information dialog (`MB_OK | MB_ICONINFORMATION`)
  - `warn(msg [, title])` — Warning dialog (`MB_OK | MB_ICONWARNING`)
  - `error(msg [, title])` — Error dialog (`MB_OK | MB_ICONERROR`)
  - `confirm(msg [, title])` -> `bool` — Yes/No question (`1` = Yes, `0` = No)
  - `confirmCancel(msg [, title])` / `askYesNoCancel(msg [, title])` -> `int` — Yes/No/Cancel (`1` = Yes, `0` = No, `-1` = Cancel)
  - `retryCancel(msg [, title])` -> `bool` — Retry/Cancel warning (`1` = Retry, `0` = Cancel)
  - `msgBox(msg, title, flags)` -> `int` — Raw Win32 `MessageBoxA` returning exact `IDOK(1)`..`IDNO(7)`
- **Input & System Common Dialogs**:
  - `prompt(msg [, defaultValue [, title]])` -> `string` — Native DPI-scaled modal Win32 input dialog (supports Enter/Esc, returns `""` on Cancel)
  - `openFile()` / `saveFile()` -> `string` — Native Explorer Open/Save File dialogs (`comdlg32.dll`)
  - `pickFolder([title])` -> `string` — Native Browse-for-Folder dialog (`SHBrowseForFolderA`)
  - `pickColor()` -> `int` — Native Color Picker returning Win32 `COLORREF` or `-1` (`ChooseColorA`)
  - `pickFont()` -> `string` — Native Font Picker returning font family name (`ChooseFontA`)
  - `printDialog()` -> `bool` — Native Print Dialog (`PrintDlgA`)
  - `aboutDialog([title [, extra]])` — Native Windows `ShellAboutA` dialog displaying your embedded app icon
- **Native C FFI (`extern` & `ffi.*`)**:
  - **Declarative, compile-time type-checked FFI** (lazy-cached native Win64 ABI tail-call trampolines supporting up to 8 arguments):
    ```js
    extern "kernel32.dll" function GetCurrentProcessId(): int;
    extern "msvcrt.dll" function c_strlen(s: string): int as "strlen";
    ```
  - **Dynamic runtime FFI**: `ffi.open(dll)`, `ffi.sym(lib, name)`, `ffi.call(fnPtr [, a0..a3])`, `ffi.cstr(ptr)`, `ffi.close(lib)`
- **UAC Elevation (`uac.*`, `<button shield>`, and `uac="..."` Manifest)**:
  - `uac.isElevated()` -> `bool` — inspects current process access token (`OpenProcessToken` + `GetTokenInformation(TokenElevation)`)
  - `uac.elevate([args])` -> `bool` — relaunches the current executable with the native Windows UAC consent prompt (`ShellExecuteA(..., "runas", ...)`)
  - `uac.runAs(exePath [, args])` -> `bool` — runs any external executable with UAC elevation
  - `<button shield onclick="...">` — displays the native Windows UAC shield icon (`BCM_SETSHIELD`) on admin-only actions
- **Daemons & Windows SCM Services (`daemon.*`, `<daemon>`, `<service>`)**:
  - `daemon.singleInstance(mutexName)` -> `bool` — named-mutex single-instance guard (`CreateMutexA` + `ERROR_ALREADY_EXISTS`)
  - `daemon.tray(tooltip)` / `daemon.notify(title, msg)` / `daemon.removeTray()` — System Tray icon and native Windows notifications (`Shell_NotifyIconA`)
  - `daemon.log(path, line)` -> `bool` — atomic kernel-append log writer (`FILE_APPEND_DATA`)
  - `daemon.sleep(ms)` / `daemon.stop()` / `daemon.running()` / `daemon.isService()` — responsive lifecycle control
  - `daemon.install(svcName, displayName)` / `daemon.uninstall(svcName)` -> `bool` — register/remove Windows Services in SCM (`OpenSCManagerA`, `CreateServiceA`, `DeleteService`)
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
- **Modules & Namespaces**:
  - Bare import: `import "math_mod.waml";` or `<import src="math_mod.waml" />`
  - Namespaced import: `import "math_mod.waml" as math;` or `<import src="math_mod.waml" as="math" />` → call via `math.square(12)` with full compile-time type & arity checks (automatic relative path resolution, cycle/duplicate deduplication, and `E0401` on missing files).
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

waml ships a dedicated compile-time diagnostic and static analysis engine ([src/diag.inc](file:///c:/Users/NiO/Desktop/waml/src/diag.inc)) written in FASM x86-64 assembly. Every diagnostic follows a **Toulmin-structured explanation layout** (Claim + Location & Multi-Line Context + Exact Caret Span + Note/Warrant + Actionable Resolution/Help) with **ANSI color highlighting** and an in-compiler **Levenshtein edit-distance engine** for `"did you mean '...'?"` typo recovery.

Compilation collects multiple diagnostics in one pass and **never writes a broken executable** if any error occurs (or if any warning occurs under `--Werror`).

### Example Diagnostic Output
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
| `E0402` | Resources | Custom `.ico` icon file not found or invalid ICO header (`icon="..."` or `--icon`) |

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
| `W0110` | Static `uac="admin"` (`requireAdministrator`) violates Principle of Least Privilege (advises default `asInvoker` + `<button shield>` + on-demand `uac.elevate()`) |

---

## Research Foundation & References

waml's diagnostic formatting, cognitive-load reduction, plain-language phrasing, exact highlight spans, and typo-recovery engine are grounded in peer-reviewed compiler usability and programming-language research:

1. **Titus Barik, Denae Ford, Emerson Murphy-Hill, and Chris Parnin (2018).** *"How Should Compilers Explain Problems to Developers?"* Proceedings of the 26th ACM Joint Meeting on European Software Engineering Conference and Symposium on the Foundations of Software Engineering (**ESEC/FSE 2018**). — Basis for waml's Toulmin-structured diagnostics (Claim, Data/Evidence, Warrant `= note:`, and Resolution `= help:`).
2. **Titus Barik, Justin Smith, Kevin Lubick, Elisabeth Holmes, Jing Feng, Emerson Murphy-Hill, and Chris Parnin (2017).** *"Do Developers Read Compiler Error Messages?"* Proceedings of the 39th International Conference on Software Engineering (**ICSE 2017**). — Motivated waml's low-cognitive-load visual layout, color hierarchy, and concise context windows.
3. **Brett A. Becker, Paul Denny, Raymond Pettit, Durell Bouchard, Dennis J. Bouvier, Brian Harrington, Amir Kamil, Amey Karkare, Chris McDonald, Peter-Michael Osera, Janice L. Pearce, and James Prather (2019).** *"Compiler Error Messages Considered Unhelpful: The Landscape of Text-Based Programming Error Message Research."* Proceedings of the Working Group Reports on Innovation and Technology in Computer Science Education (**ITiCSE-WGR 2019**). — Guided beginner-accessible vocabulary and elimination of opaque internal parser jargon.
4. **V. Javier Traver (2010).** *"On Compiler Error Messages: What They Say and What They Mean."* *Advances in Human-Computer Interaction*, Vol. 2010, Article ID 602570, DOI: `10.1155/2010/602570`. — Guided bridging symptom-vs-cause gaps (citing original `const` / duplicate `id` / function definition lines and unclosed tag origins).
5. **Guillaume Marceau, Kathi Fisler, and Shriram Krishnamurthi (2011).** *"Measuring the Effectiveness of Error Messages Designed for Novice Programmers."* Proceedings of the 42nd ACM Technical Symposium on Computer Science Education (**SIGCSE 2011**, Best Paper Award). — Guided exact byte-offset highlight spans (`^^^^`) aligned to the user's HTML+JS constructs rather than raw token offsets.
6. **Vladimir I. Levenshtein (1966).** *"Binary Codes Capable of Correcting Deletions, Insertions, and Reversals."* *Soviet Physics Doklady*, 10(8), 707–710. — Basis for the Wagner–Fischer dynamic-programming edit-distance engine implemented in x86-64 assembly (`src/diag.inc`) powering `"did you mean '...'?"` recovery across tags, attributes, input types, variables, controls, DOM properties/methods, and functions.
7. **Jerome H. Saltzer and Michael D. Schroeder (1975).** *"The Protection of Information in Computer Systems."* *Proceedings of the IEEE*, 63(9), 1278–1308. — Foundational Principle of Least Privilege and Privilege Separation behind waml's default `asInvoker` UAC manifest, compile-time `W0110` warning on static `requireAdministrator`, and on-demand `uac.elevate()` / `uac.runAs()` elevation.
8. **Sara Motiee, Kirstie Hawkey, and Konstantin Beznosov (2010).** *"Do Windows Users Follow the Principle of Least Privilege? Investigating User Account Control Practices."* Proceedings of the 6th Symposium on Usable Privacy and Security (**SOUPS 2010**). — Motivated explicit visual elevation signaling (`<button shield>` via `BCM_SETSHIELD`) and avoiding unnecessary UAC prompts that induce user security fatigue.
9. **George Candea, Shinichi Kawamoto, Yuichi Fujiki, Greg Friedman, and Armando Fox (2004).** *"Microreboot — A Technique for Cheap Recovery."* Proceedings of the 6th USENIX Symposium on Operating Systems Design and Implementation (**OSDI 2004**) & **W. Richard Stevens and Stephen A. Rago**, *Advanced Programming in the UNIX Environment* (Daemonization Protocol). — Informed waml's stateless, crash-isolated daemon/service architecture: single-instance mutex locks (`daemon.singleInstance`), responsive stop-polling (`<=50ms` SCM `SERVICE_CONTROL_STOP` shutdown), atomic kernel-append logging (`FILE_APPEND_DATA`), and decoupled Win32 SCM lifecycle (`StartServiceCtrlDispatcherA` with automatic standalone dev fallback).

---

## Project Layout

```text
waml/
  src/
    waml.asm      # FASM x86-64 compiler entry point, CLI flags, file I/O
    defs.inc         # Token/span structs, 24 control kinds, target .data & PE64 constants
    diag.inc         # Toulmin diagnostic renderer, ANSI VT100, Levenshtein engine, static analyzer & --debug dumper
    html_parser.inc  # HTML tag/attribute parser with compile-time validation & recovery
    lexer.inc        # JavaScript tokenizer with exact byte-offset spans & lexer diagnostics
    codegen.inc      # Direct x86-64 machine-code & RIP-relative fixup emitters
    runtime.inc      # Target Win32 runtime (ComCtl v6, DPI v2, WndProc, dialogs, helpers)
    parser.inc       # JS parser, type/const/arity/DOM safety checks & Win32 glue emitter
    pe_emit.inc      # Standalone PE64 builder (.text, .rdata/IAT, .data, .rsrc manifest)
  examples/
    hello.waml         # Minimal HTML + JS Win32 app
    counter.waml       # Interactive counter, greeter & progress bar
    todo.waml          # To-do list manager with listbox, checkbox & live timer
    notepad.waml       # Mini notepad with menu bar, file dialogs & textarea
    showcase.waml      # All 24 Win32/ComCtl v6 controls + menus + tooltips + dialogs
    cli_test.waml      # Native CLI JavaScript test suite
    math_mod.waml      # Reusable typed waml v2.0 module
    autolayout.waml    # Zero-coordinate auto-layout GUI demo using <row>, modules & null safety
    v2_test.waml       # Native CLI test suite for v2.0 types, null safety, modules, arrays, maps & mem
    ffi_test.waml      # Native CLI C FFI test suite (extern + dynamic ffi.*)
    production_app.waml # Pure coordinate-free HTML app with icon, version info, all dialogs & C FFI
    daemon_demo.waml   # Headless background daemon with named mutex, tray icon & atomic logging
    service_demo.waml  # Native Windows SCM service (StartServiceCtrlDispatcherA + dev fallback)
    uac_manager.waml   # Least-privilege UAC & SCM service manager with <button shield> & uac.elevate()
    unicode_gui.waml   # Coordinate-free UTF-16LE Unicode (*W) Win32 GUI demo (Bangla, CJK, namespaces)
    unicode_ns_test.waml # Native CLI test for namespaces, UTF-16 CreateFileW & >4KB dynamic heap strings
    waml.ico      # Multi-size (16x16 + 32x32) 32-bit RGBA sample application icon
  build.ps1          # Assembles waml.exe, compiles all examples (--Werror) & runs tests
```

---

## Production Code Signing (Authenticode & SmartScreen)

Every `waml`-emitted PE64 binary already includes a valid Windows `MapFileAndCheckSum`-verified PE32+ CheckSum, `VS_VERSION_INFO`, `RT_MANIFEST` (`<trustInfo>`), ASLR (`DYNAMIC_BASE` + `HIGH_ENTROPY_VA`), and DEP/NX, making it immediately ready for Windows Authenticode signing. Signing release executables (especially daemons, SCM services, or apps using `uac.elevate()`) prevents Windows Defender SmartScreen warnings and heuristic false positives:

```powershell
# 1. Build with full production metadata & icon
.\waml.exe app.waml -o release\MyApp.exe --icon app.ico --app "MyApp" --ver 1.0.0.0 --author "Your Name"

# 2. Sign with Windows SDK signtool.exe (SHA-256 + RFC 3161 timestamp)
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /f cert.pfx /p <password> release\MyApp.exe

# 3. Verify signature & PE integrity
signtool verify /pa /v release\MyApp.exe
```

---

## Author & Credits

- **Created & Designed by:** **Nader Mahbub Khan**
- Run `.\waml.exe --about` to view compiler version and author credits directly from the binary.
