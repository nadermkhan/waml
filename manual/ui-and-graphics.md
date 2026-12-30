# Native Win32 UI, Layout, Dialogs, Reactivity, and 2D Graphics

Waml compiles HTML-style tags straight into native Win32 (`CreateWindowExW`) and Common Controls v6 (`ICC_*` `0xFFFF`) windows with Per-Monitor DPI Awareness v2 and full UTF-16LE Unicode text.

## 1. Root Elements

| Tag | Subsystem | Purpose |
|---|---|---|
| `<window>` | GUI | Main Win32 desktop window (`resizable="true"` opt-in; defaults to fixed size) |
| `<dialog>` | GUI | Native modal sub-window (`dlg.open()`, `dlg.close()`) |
| `<daemon>` | GUI (hidden) | Headless background process with optional system tray icon |
| `<service>` | GUI (hidden) | Windows Service Control Manager (SCM) service with standalone fallback |
| `<console />` | CLI | Windows Console subsystem executable with `CP_UTF8` output |

### `<window>` Attributes and Lifecycle Hooks

```html
<window title="Waml Editor" width=720 height=480 resizable="true" theme="dark"
        icon="app.ico" uac="asInvoker"
        onload="init()"
        onresize="onResize()"
        onkeydown="onKey()"
        onfocus="onFocus()"
        onblur="onBlur()"
        ondrop="onDrop()"
        onclose="if (dirty) event.preventDefault();"
        onunload="cleanup()">
</window>
```

| Hook | Win32 Message | Event Object Fields / Behavior |
|---|---|---|
| `onload` | After `RT_CREATE_CONTROLS` + `RT_WIN_INIT` + initial `RT_SYNC_BINDINGS` | Runs once before `ShowWindow` |
| `onclose` | `WM_CLOSE` | Veto close with `event.preventDefault()`, `return false;`, or returning a `false` bool |
| `onunload` | `WM_DESTROY` | Runs **after** all active `<timer>` handles are killed (`KillTimer`), before `PostQuitMessage` |
| `onresize` | `WM_SIZE` | `event.width`, `event.height` (client dimensions in physical pixels) |
| `onkeydown` | `WM_KEYDOWN` | `event.key` (`VK_*`), `event.ctrl`, `event.shift`, `event.alt` |
| `onfocus` / `onblur` | `WM_SETFOCUS` / `WM_KILLFOCUS` | Window activation / deactivation |
| `ondrop` | `WM_DROPFILES` | Enables `DragAcceptFiles`; dropped UTF-8 path exposed in `event.file` |

Unused hooks emit zero dispatch code in `RT_WNDPROC`.

---

## 2. All 35 Native Controls and 32-Bit Attribute Schema

Every HTML attribute on every control is validated at compile time against `ctrl_attr_caps` (`src/html_parser.inc`). Unsupported attributes fail with `E0207` and name the exact valid controls. Every control supports `visible` (static or reactive `visible={{flag}}`).

> **Component-by-Component Reference:** For individual Windows 11 screenshots, hand-drawn anatomy diagrams, When to Use / Avoid When guidelines, runnable examples, attributes, script APIs, events, and keyboard/DPI notes for every single one of the 35 controls, see **[Native Controls Reference (`manual/controls.md`)](controls.md)**.

### Real Windows 11 Screenshots

Captured directly from running Waml-compiled executables on Windows 11 (Common Controls v6 + Per-Monitor DPI v2):

| Forms, Inputs, Toggle & Shield Button | Ranges, Pickers & Calendar |
| :---: | :---: |
| ![Waml Forms and Inputs](../docs/public/images/controls/controls-forms.png) | ![Waml Ranges, Pickers and Calendar](../docs/public/images/controls/controls-ranges-pickers.png) |

| Toolbar, Tabs, Table, Tree, Splitter & RichEdit | Panels, Dropzone, Toggle & Scrollview |
| :---: | :---: |
| ![Waml Collections, Trees, Tables and Splitters](../docs/public/images/controls/controls-collections.png) | ![Waml Panels, Dropzone, Toggle and Scrollview](../docs/public/images/controls/controls-panels.png) |

| Windows 11 Dark Mode, Canvas & Embedded PNG | UTF-16LE Unicode GUI |
| :---: | :---: |
| ![Waml Dark Mode and 2D Canvas](../docs/public/images/controls/controls-dark-canvas.png) | ![Waml Unicode GUI](../docs/public/images/controls/controls-unicode.png) |

| Minimal Hello Window (`hello.exe`, 25.6 KB) | Native Modal `<dialog>` |
| :---: | :---: |
| ![Waml Hello Window](../docs/public/images/controls/window-hello.png) | ![Waml Modal Dialog](../docs/public/images/controls/controls-dialog.png) |

| # | Tag (Aliases) | Win32 Class | Supported Extra Attributes (beyond `id`, `x/y/w/h`, `anchor/flex`, `tip`, `visible`) |
|---:|---|---|---|
| 0 | `<label>` (`<h1>`–`<h3>`, `<p>`, `<span>`, `<lbl>`) | `STATIC` | `text`/`title`/`label`, `bold`, `size`, `color`, `align` |
| 1 | `<button>` (`<btn>`) | `BUTTON` | `text`, `shield`, `onclick`, `disabled`, `bold`, `size`, `color`, `align` |
| 2 | `<input>` | `EDIT` | `type` (`text`, `password`, `checkbox`, `radio`, `range`, `date`, `time`, `button`, `number`), `text`, `value`, `placeholder`, `disabled`, `readonly`, `min`, `max`, `bold`, `size`, `color`, `onchange`, `oninput` |
| 3 | `<password>` (`<pass>`) | `EDIT` (`ES_PASSWORD`) | `text`, `value`, `placeholder`, `disabled`, `readonly`, `bold`, `size`, `color`, `onchange`, `oninput` |
| 4 | `<textarea>` (`<memo>`) | `EDIT` (multiline) | `text`, `value`, `disabled`, `readonly`, `bold`, `size`, `color`, `onchange`, `oninput` |
| 5 | `<checkbox>` (`<chk>`) | `BUTTON` (`BS_AUTOCHECKBOX`) | `text`, `checked` (static or `{{flag}}`), `onclick`, `onchange`, `disabled`, `bold`, `size`, `color` |
| 6 | `<radio>` (inside `<radiogroup>`) | `BUTTON` (`BS_AUTORADIOBUTTON`) | `text`, `checked`, `onclick`, `onchange`, `disabled`, `bold`, `size`, `color` (`WS_GROUP` auto-set on first child of `<radiogroup>`) |
| 7 | `<progress>` (`<bar>`) | `msctls_progress32` | `value`, `indeterminate`, `min`, `max` (`PBM_SETRANGE32`) |
| 8 | `<slider>` (`<range>`) | `msctls_trackbar32` | `value`, `min`, `max` (`TBM_SETRANGEMIN`/`MAX`), `onchange`, `disabled` |
| 9 | `<listbox>` (`<list>`) | `LISTBOX` | `value`, `multiple` (`LBS_MULTIPLESEL`), `onchange`, `ondblclick`, `disabled`, `<option>` + `.selectedText`, `.count`, `.selectedItems()` |
| 10 | `<select>` (`<dropdown>`, `<combo>`) | `COMBOBOX` | `value`, `editable` (`CBS_DROPDOWN`), `onchange`, `oninput`, `disabled`, `<option>` + `.text`, `.selectedText`, `.count` |
| 11 | `<group>` (`<fieldset>`, `<box>`) | `BUTTON` (`BS_GROUPBOX`) | `text`/`title`, `bold`, `size`, `color` |
| 12 | `<hr>` (`<divider>`, `<sep>`) | `STATIC` (`SS_ETCHEDHORZ`) | `id`, `x/y/w/h`, `anchor/flex`, `visible` only |
| 13 | `<scrollbar>` (`<scroll>`) | `SCROLLBAR` | `value`, `onchange`, `disabled` |
| 14 | `<statusbar>` (`<status>`) | `msctls_statusbar32` | `id`, `text`, `parts="180,140,-1"`, `visible` + `.setPart(i, txt)`, `.setParts(csv)` |
| 15 | `<tabs>` (`<tab>`) | `SysTabControl32` | `value`, `onchange`, `disabled`, `<option>` or declarative `<tab title="...">...</tab>` panels + `.count` |
| 16 | `<spinner>` (`<spin>`) | `msctls_updown32` | `id`, `value`, `min`, `max` (`UDM_SETRANGE32`), `disabled`, `visible` |
| 17 | `<datepicker>` (`<date>`, `<input type="time">`) | `SysDateTimePick32` | `value` (`"YYYY-MM-DD"` or `"HH:MM:SS"` via `DTM_*`), `mode="time"` (`DTS_TIMEFORMAT`), `onchange`, `disabled` |
| 18 | `<calendar>` (`<cal>`) | `SysMonthCal32` | `value` (`"YYYY-MM-DD"` via `MCM_*`), `onchange`, `disabled` |
| 19 | `<tree>` (`<treeview>`) | `SysTreeView32` | `onchange`, `ondblclick`, `disabled`, `<option>` + `.selected`, `.count`, `.add()` (returns `int`), `.addChild(parent, txt)`, `.expand(item)` |
| 20 | `<table>` (`<listview>`, `<grid>`) | `SysListView32` | `columns="A,B,C"`, `checkboxes` (`LVS_EX_CHECKBOXES`), `<thead>`/`<th>`/`<tr>`/`<td>`, `onchange`, `ondblclick`, `disabled` + `.addColumn()`, `.addRow()`, `.setCell()`, `.getCell()`, `.isChecked(r)`, `.setChecked(r, b)`, `.rowCount`, `.count` |
| 21 | `<a>` (`<link>`) | `SysLink` | `text`, `onclick`, `disabled` |
| 22 | `<ip>` (`<ipinput>`) | `SysIPAddress32` | `value` (`"a.b.c.d"`), `disabled` |
| 23 | `<hotkey>` (`<shortcut>`) | `msctls_hotkey32` | `value`, `disabled` |
| 24 | `<img>` (`<image>`) | `WamlGfxClass` | `src` (file path or `embed:asset`) |
| 25 | `<canvas>` | `WamlGfxClass` | base attributes (`id`, `x/y/w/h`, `anchor/flex`, `tip`, `visible`) |
| 26 | `<richedit>` (`<codeedit>`) | `RICHEDIT50W` (`msftedit.dll`) | `text`, `value`, `disabled`, `readonly`, `bold`, `size`, `color`, `onchange`, `oninput` + `.append(txt[, rgb])`, `.clear()` |
| 27 | `<toolbar>` | `ToolbarWindow32` | child `<item title="..." onclick="..." />` and `<hr />` |
| 28 | `<commandlink>` | `BUTTON` (`BS_COMMANDLINK`) | `text`, `note`, `shield`, `onclick`, `disabled` |
| 29 | `<splitbutton>` | `BUTTON` (`BS_SPLITBUTTON`) | `text`, `onclick`, `disabled`, child `<item>` / `<hr />` dropdown menu |
| 30 | `<scrollview>` (`<div scrollable>`) | `WamlScrollClass` | `scrollable`, auto vertical scrollbar (`WM_VSCROLL` + `WM_MOUSEWHEEL`) |
| 31 | `<splitter>` (`<split>`) | `WamlSplitClass` | `split`, `value` (live `SetWindowPos` + `WM_PAINT` divider + `WM_SIZE`), two `<pane>` children |
| 32 | `<panel>` (`<card>`) | `WamlPanelClass` | `bg="#RRGGBB"`, `border`, auto-layout container for child controls |
| 33 | `<dropzone>` | `WamlDropClass` | `text`, `ondrop`, `disabled` — native `WM_DROPFILES` dashed drop target (`event.file`) |
| 34 | `<toggle>` (`<switch>`) | `WamlToggleClass` | `text`, `checked` (static or `{{flag}}`), `value`, `onclick`, `onchange`, `disabled` — DPI-aware owner-drawn pill switch |

`<input type="...">` supports `text`, `password`, `checkbox`, `radio`, `range`, `date`, `time`, `button`, and `number` (`min`/`max` + auto-buddied `msctls_updown32`, `E0206` otherwise), and attribute order is independent (e.g., `<input checked type="checkbox" />` validates cleanly).

Modern Vista+ dialogs and non-blocking notifications are available via `taskDialog(title, header, body [, buttonsMask [, iconId]]): int` and `toast(title, message)` (`notify` alias, `Shell_NotifyIconA` `NIF_INFO`).

### Standard Form Attributes and Keyboard Navigation

- `placeholder="Enter text..."` emits `SendMessageW(hwnd, EM_SETCUEBANNER=0x1501, 0, wstr)` on `<input>` and `<password>`.
- `disabled` (or `disabled="true"`) emits `EnableWindow(hwnd, 0)` on any interactive control.
- `readonly` (or `readonly="true"`) emits `SendMessageW(hwnd, EM_SETREADONLY=0x00CF, 1, 0)` on `<input>`, `<password>`, and `<textarea>`.
- All interactive controls receive `WS_TABSTOP` (`0x00010000`), and both `RT_MSG_LOOP` and modal `<dialog>` loops dispatch through `IsDialogMessageW` for native `Tab`, `Shift+Tab`, `Enter`, and `Esc` keyboard focus cycling (automatically skipping disabled controls).

---

## 3. Auto-Layout and Responsive Anchoring

Coordinates `x`, `y`, `w`/`width`, `h`/`height` are individually optional:
- Omit them to stack controls top-to-bottom automatically (with automatic `<window>` height fitting when `height` is omitted).
- Wrap controls in `<row>...</row>` (or `<hstack>`) for horizontal left-to-right placement, and `<col>` / `<div>` / `<section>` / `<form>` / `<br />` for vertical grouping.
- On `resizable="true"` windows, add `anchor="fill"`, `anchor="stretch"`, `anchor="bottom,right"`, `anchor="left,top,right,bottom"`, or `flex="1"` on child controls. Waml compiles `RT_ON_RESIZE_LAYOUT` using atomic `BeginDeferWindowPos` / `DeferWindowPos` / `EndDeferWindowPos` to reflow controls on `WM_SIZE` without flicker.

---

## 4. Menus, Context Menus, and Native Accelerators

```html
<menu title="&File">
    <item title="Save" shortcut="Ctrl+S" onclick="saveFileNow()" />
    <item title="Open" shortcut="Ctrl+Shift+O" onclick="openFileNow()" />
    <hr />
    <item title="Exit" onclick="close()" />
</menu>

<contextmenu>
    <item title="Refresh" onclick="refresh()" />
    <hr />
    <item title="Quit" onclick="close()" />
</contextmenu>
```

- Menu `shortcut="..."` entries compile to a native Win32 6-byte `ACCEL` table (`CreateAcceleratorTableW` + `TranslateAcceleratorW`), and append `\t<shortcut>` to the menu label automatically.
- `<contextmenu>` creates a popup `HMENU` displayed via `TrackPopupMenuEx` on `WM_CONTEXTMENU` (right-click) and tray icon right-click.

---

## 5. Native Modal `<dialog>` Sub-Windows

Declare custom multi-control modal dialogs at top level alongside `<window>`:

```html
<dialog id="settingsDlg" title="Settings" width=340 height=190>
    <label id="dlgHint">Current user: {{user}}</label>
    <input id="dlgName" placeholder="Enter display name..." />
    <row>
        <button onclick="saveSettings()">Save</button>
        <button onclick="settingsDlg.close()">Cancel</button>
    </row>
</dialog>
```

- `settingsDlg.open()` disables the owner window (`EnableWindow(G_HWND, 0)`), opens a centered DPI-scaled modal Win32 window (`WamlDlgClass`), populates all child controls and their `placeholder`/`disabled`/`readonly`/`{{state}}` bindings, and runs a nested `IsDialogMessageW` message loop.
- `settingsDlg.close()` destroys the dialog window, wakes the nested loop, re-enables the owner window, and restores foreground focus.
- Apps without `<dialog>` emit 0 bytes of dialog runtime.

---

## 6. Reactive `state` and `{{...}}` UI Bindings

Declare reactive variables with `state` and interpolate them directly in control text, captions, or `value` attributes:

```html
<window title="Reactive Counter" width=360 height=180>
    <label id="lbl">Count: {{count}} ({{phase}})</label>
    <progress id="bar" value={{count}} />
    <button onclick="count = count + 10; phase = 'Active';">+10</button>
</window>

<script>
    state count: int = 20;
    state phase: string = "Idle";
</script>
```

How it lowers to native code:
- The compiler generates one native routine `RT_SYNC_BINDINGS(changed_sym_off)` with compile-time dependency filtering: mutating a single `state` variable updates only bindings that reference it, skipping unrelated controls and guarding any currently focused text edit box (`GetFocus() == hwnd`) so user typing and caret position are never clobbered.
- Supports text/caption templates, `value={{...}}`, `checked={{flag}}`, `disabled={{flag}}`, `visible={{!flag}}`, struct field paths (`{{profile.name}}`), and collection lengths (`{{items.length}}`).
- `RT_WIN_INIT` calls `RT_SYNC_BINDINGS(0)` before `onload`; `RT_DLG_CREATE_CTRLS` runs all unified InitOps + `RT_SYNC_BINDINGS(0)` on `<dialog>` open, and zeroes dialog child `HWND`s on `WM_DESTROY` so closed dialogs never receive stale updates.
- Every assignment (`=`, `++`, `--`, `+=`, `-=`, `*=`), struct field mutation (`s.field = ...`), and collection mutation (`arr.push/pop/clear`, `map.set/delete/clear`) on reactive state syncs dependent bindings automatically.
- Undefined variable references inside `{{...}}` fail at compile time with `E0301`.

---

## 7. Windows 11 Dark Mode, 2D `<canvas>`, `<img>`, and Single-EXE `embed:` Assets

### Windows 11 Dark Mode (`theme="dark"`)

Setting `theme="dark"` (or `dark="true"`) on `<window>` enables tree-shaken `emit_dark_runtime` (`src/gfx_runtime.inc`):
- Calls `DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE=20, &1, 4)` from `dwmapi.dll`.
- Applies `SetWindowTheme(hwnd, L"DarkMode_Explorer", NULL)` from `uxtheme.dll` to child controls.
- Paints window backgrounds (`#202020`) and edit/list surfaces (`#2D2D2D`) with white text via `WM_ERASEBKGND`, `WM_CTLCOLORSTATIC`, `WM_CTLCOLOREDIT`, `WM_CTLCOLORBTN`, and `WM_CTLCOLORLISTBOX`.

### 2D `<canvas>` and `<img>`

`<canvas>` creates an off-screen double-buffered `HDC` + `HBITMAP` (`CreateCompatibleDC` + `CreateCompatibleBitmap`) and blits atomically on `WM_PAINT` (`BitBlt`). Drawing methods accept `0xRRGGBB` hex colors:

| Method | Behavior |
|---|---|
| `cv.clear([rgb])` | Fills the entire back-buffer with `rgb` (defaults to black) |
| `cv.fillRect(x, y, w, h, rgb)` | Draws a solid filled rectangle |
| `cv.drawRect(x, y, w, h, rgb)` | Draws a 1-pixel rectangle outline |
| `cv.drawLine(x1, y1, x2, y2, rgb)` | Draws a line segment between `(x1, y1)` and `(x2, y2)` |
| `cv.fillCircle(cx, cy, radius, rgb)` | Draws a filled circle centered at `(cx, cy)` |
| `cv.drawText(x, y, text, rgb)` | Renders UTF-16LE ClearType text at `(x, y)` |
| `cv.drawImage(x, y, w, h, pathOrEmbed)` | Draws a file-backed or `embed:` PNG/JPEG/BMP image scaled to `w x h` |

`<img>` loads PNG, JPEG, or BMP files via `gdiplus.dll` from initial `src="..."` or runtime `pic.src = "..."`.

### Single-EXE Embedded Assets (`embed:`)

Prefix any image path with `embed:` in `<img src="embed:logo.png" />`, `pic.src = "embed:logo.png"`, or `cv.drawImage(0, 0, 64, 64, "embed:logo.png")`:
- At compile time, `embed_maybe_transform` (`src/pe_emit.inc`) reads the raw bytes (relative to the `.waml` file, with CWD fallback), stages them into `.rsrc` `RT_RCDATA` (IDs `101..116`, up to 16 assets / 2 MB total; `E0403` if missing), and rewrites the runtime literal to `"embed:#101"`.
- At runtime, `RT_GDIP_LOAD_IMG` (`src/gfx_runtime.inc`) calls `FindResourceA` -> `LoadResource` -> `LockResource` -> `GlobalAlloc(GMEM_MOVEABLE)` -> `CreateStreamOnHGlobal` -> `GdipLoadImageFromStream` -> `IStream::Release()`. The output `.exe` renders the image with zero external asset files on disk.

See [examples/dark_gfx_test.waml](../examples/dark_gfx_test.waml), [examples/tier1_ui_embed_test.waml](../examples/tier1_ui_embed_test.waml), and [examples/tier3_dialog_state_test.waml](../examples/tier3_dialog_state_test.waml).
