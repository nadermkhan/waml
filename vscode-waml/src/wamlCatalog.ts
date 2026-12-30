export interface DocEntry {
  name: string;
  detail: string;
  doc: string;
  snippet?: string;
}

export const WAML_TAGS: DocEntry[] = [
  { name: 'window', detail: 'Root Win32 GUI window', doc: 'Main application window. Supports `title`, `width`, `height`, `resizable="true"`, `theme="dark"`, `uac`, `icon`, and lifecycle hooks (`onload`, `onclose`, `onunload`, `onresize`, `onkeydown`, `onfocus`, `onblur`, `ondrop`).', snippet: 'window title="${1:App}" width=${2:480} height=${3:320}>\n\t$0\n</window>' },
  { name: 'dialog', detail: 'Native modal Win32 sub-window', doc: 'Declarative modal dialog (`id`, `title`, `width`, `height`). Open with `dlg.open()` and close with `dlg.close()`. Child controls support auto-layout, `{{state}}` bindings, and Tab navigation.', snippet: 'dialog id="${1:dlg}" title="${2:Dialog}" width=${3:360} height=${4:200}>\n\t$0\n</dialog>' },
  { name: 'console', detail: 'Console CLI subsystem root', doc: 'Emits a Windows Console (`PE_SUBSYS_CLI`) executable with UTF-8 output (`CP_UTF8`).', snippet: 'console />' },
  { name: 'daemon', detail: 'Headless background daemon', doc: 'Background Windows daemon with `name`, `interval`, `tray`, `onstart`, `ontick`, `onstop`.', snippet: 'daemon name="${1:MyDaemon}" interval=${2:5000} ontick="${3:tick()}" />' },
  { name: 'service', detail: 'Windows SCM service', doc: 'Windows Service Control Manager service with standalone fallback.', snippet: 'service name="${1:MyService}" interval=${2:5000} ontick="${3:tick()}" />' },
  { name: 'script', detail: 'Waml JS/TS logic block', doc: 'Native-compiled Waml script block supporting static types, SSE2 `float`, `T[]`, `struct`, and Win32 APIs.', snippet: 'script>\n$0\n</script>' },
  { name: 'menu', detail: 'Top-level menu bar dropdown', doc: 'Win32 menu bar entry containing `<item>` and `<hr />`.', snippet: 'menu title="${1:&File}">\n\t<item title="${2:Exit}" onclick="close()" />\n</menu>' },
  { name: 'contextmenu', detail: 'Right-click & tray popup menu', doc: 'Native `TrackPopupMenuEx` popup menu shown on `WM_CONTEXTMENU` or tray right-click.', snippet: 'contextmenu>\n\t<item title="${1:Action}" onclick="${2:onAction()}" />\n</contextmenu>' },
  { name: 'item', detail: 'Menu or contextmenu item', doc: 'Menu item supporting `title`, `onclick`, and Win32 accelerator `shortcut="Ctrl+S"`.', snippet: 'item title="${1:Save}" shortcut="${2:Ctrl+S}" onclick="${3:save()}" />' },
  { name: 'timer', detail: 'Win32 WM_TIMER interval', doc: 'Periodic timer firing `ontick` every `ms` milliseconds. Automatically killed before `onunload`.', snippet: 'timer ms=${1:1000} ontick="${2:tick()}" />' },
  { name: 'row', detail: 'Horizontal auto-layout row', doc: 'Stacks child controls left-to-right automatically when `x`/`y` are omitted.', snippet: 'row>\n\t$0\n</row>' },
  { name: 'col', detail: 'Vertical auto-layout column', doc: 'Stacks child controls top-to-bottom automatically.', snippet: 'col>\n\t$0\n</col>' },
  { name: 'label', detail: 'Win32 STATIC text label', doc: 'Displays text (`.text` / `.value`). Aliases: `<p>`, `<span>`, `<lbl>`.', snippet: 'label id="${1:lbl}">${2:Text}</label>' },
  { name: 'button', detail: 'Win32 BUTTON control', doc: 'Clickable push button. Supports `onclick`, `tip`, and UAC `shield` icon.', snippet: 'button id="${1:btn}" onclick="${2:onClick()}">${3:Click}</button>' },
  { name: 'input', detail: 'Win32 single-line EDIT', doc: 'Single-line text box. Supports `type="text|password|checkbox|radio|range|date|button"`, `oninput`, `onchange`.', snippet: 'input id="${1:box}" value="${2:}" />' },
  { name: 'password', detail: 'Masked password EDIT', doc: 'Win32 `ES_PASSWORD` masked input control.', snippet: 'password id="${1:pwd}" />' },
  { name: 'textarea', detail: 'Win32 multi-line EDIT', doc: 'Multi-line scrollable text editor with dynamic heap UTF-16LE buffers (no 4 KB limit).', snippet: 'textarea id="${1:editor}" anchor="fill" />' },
  { name: 'checkbox', detail: 'Win32 BS_AUTOCHECKBOX', doc: 'Boolean checkbox (`.checked`).', snippet: 'checkbox id="${1:chk}">${2:Enable}</checkbox>' },
  { name: 'radio', detail: 'Win32 BS_AUTORADIOBUTTON', doc: 'Radio option button (`.checked`).', snippet: 'radio id="${1:rad}">${2:Option}</radio>' },
  { name: 'select', detail: 'Win32 COMBOBOX dropdown', doc: 'Dropdown combo box populated with `<option>` children (`.index`, `.add()`, `.clear()`).', snippet: 'select id="${1:sel}">\n\t<option>${2:One}</option>\n</select>' },
  { name: 'listbox', detail: 'Win32 LISTBOX control', doc: 'Scrollable list supporting `onchange`, `ondblclick`, `.add()`, `.remove()`, `.clear()`.', snippet: 'listbox id="${1:list}" anchor="fill" />' },
  { name: 'progress', detail: 'ComCtl v6 progress bar', doc: 'Native progress bar (`0..100` via `.value`).', snippet: 'progress id="${1:bar}" value=50 />' },
  { name: 'slider', detail: 'ComCtl v6 trackbar slider', doc: 'Native horizontal slider (`0..100` via `.value`, `onchange`).', snippet: 'slider id="${1:sld}" value=50 onchange="${2:onSlide()}" />' },
  { name: 'statusbar', detail: 'ComCtl v6 bottom status bar', doc: 'Auto-docked window status bar (`.text`).', snippet: 'statusbar id="${1:sb}" text="${2:Ready}" />' },
  { name: 'tabs', detail: 'ComCtl v6 SysTabControl32', doc: 'Native tab strip populated with `<option>` tabs.', snippet: 'tabs id="${1:tabs}">\n\t<option>${2:Tab 1}</option>\n</tabs>' },
  { name: 'table', detail: 'ComCtl v6 SysListView32', doc: 'Report-mode list view supporting `ondblclick`, `.add()`, `.remove()`, `.clear()`.', snippet: 'table id="${1:grid}" anchor="fill" />' },
  { name: 'tree', detail: 'ComCtl v6 SysTreeView32', doc: 'Hierarchical tree control supporting `ondblclick` and `.add()`.', snippet: 'tree id="${1:tv}" anchor="fill" />' },
  { name: 'datepicker', detail: 'ComCtl v6 SysDateTimePick32', doc: 'Native Windows date picker control.', snippet: 'datepicker id="${1:dp}" />' },
  { name: 'calendar', detail: 'ComCtl v6 SysMonthCal32', doc: 'Native month calendar widget.', snippet: 'calendar id="${1:cal}" />' },
  { name: 'spinner', detail: 'ComCtl v6 Up-Down spinner', doc: 'Numeric up-down buddy spinner.', snippet: 'spinner id="${1:sp}" />' },
  { name: 'a', detail: 'ComCtl v6 SysLink', doc: 'Clickable native hyperlink control (`onclick`).', snippet: 'a onclick="${1:openUrl(\"https://nadermkhan.github.io/waml/\")}">${2:Learn more}</a>' },
  { name: 'ip', detail: 'ComCtl v6 SysIPAddress32', doc: 'Native IPv4 address input (`.value` `"a.b.c.d"`).', snippet: 'ip id="${1:ipbox}" value="127.0.0.1" />' },
  { name: 'hotkey', detail: 'ComCtl v6 msctls_hotkey32', doc: 'Native keyboard shortcut capture box.', snippet: 'hotkey id="${1:hk}" />' },
  { name: 'group', detail: 'Win32 group box', doc: 'Titled group frame (`<fieldset>`).', snippet: 'group title="${1:Settings}" />' },
  { name: 'img', detail: 'GDI+ Image control (PNG/JPG/BMP)', doc: 'Renders images via `gdiplus.dll`. Set initial `src="..."` or mutate `img.src = "path.png"` at runtime.', snippet: 'img id="${1:pic}" src="${2:image.png}" w=${3:200} h=${4:150} />' },
  { name: 'canvas', detail: 'Double-buffered 2D GDI/GDI+ canvas', doc: 'Flicker-free off-screen 2D drawing surface (`clear`, `fillRect`, `drawRect`, `drawLine`, `fillCircle`, `drawText`, `drawImage`).', snippet: 'canvas id="${1:cv}" w=${2:320} h=${3:200} />' },
  { name: 'option', detail: 'Item inside select/listbox/tabs/tree/table', doc: 'Declarative initial option text.', snippet: 'option>${1:Item}</option>' },
  { name: 'hr', detail: 'Horizontal separator / menu divider', doc: 'Visual divider line or menu separator.', snippet: 'hr />' },
  { name: 'import', detail: 'Import external .waml module', doc: 'Imports functions from another `.waml` file with optional namespace `as="ns"`.', snippet: 'import src="${1:mod.waml}" as="${2:mod}" />' }
];

export const WAML_ATTRS: DocEntry[] = [
  { name: 'id', detail: 'Control identifier', doc: 'Binds this Win32 control to a compile-time checked identifier in `<script>`.', snippet: 'id="${1:ctrl}"' },
  { name: 'title', detail: 'Window/menu/group title', doc: 'Caption text.', snippet: 'title="${1:Title}"' },
  { name: 'text', detail: 'Control display text', doc: 'Initial text content.', snippet: 'text="${1:Text}"' },
  { name: 'value', detail: 'Initial value', doc: 'Initial text or numeric value (`0..100` for progress/slider).', snippet: 'value="${1:}"' },
  { name: 'theme', detail: 'Window color theme', doc: 'Set `theme="dark"` for Windows 11 immersive dark titlebar, `DarkMode_Explorer` controls, and dark brushes.', snippet: 'theme="dark"' },
  { name: 'resizable', detail: 'Allow window resizing', doc: 'Windows default to non-resizable; set `resizable="true"` to enable sizing frame & maximize box.', snippet: 'resizable="true"' },
  { name: 'anchor', detail: 'Responsive WM_SIZE anchor', doc: 'Atomic `DeferWindowPos` reflow: `"fill"`, `"stretch"`, `"bottom,right"`, `"left,top,right,bottom"`.', snippet: 'anchor="${1|fill,stretch,bottom-right,left-top-right|}"' },
  { name: 'flex', detail: 'Auto-stretch control', doc: 'Shorthand `flex="1"` anchors control horizontally (or fills vertically for multiline/list controls).', snippet: 'flex="1"' },
  { name: 'shortcut', detail: 'Win32 menu accelerator', doc: 'Compiled into a native Win32 accelerator table (e.g. `"Ctrl+S"`, `"Ctrl+Shift+O"`, `"F5"`).', snippet: 'shortcut="${1:Ctrl+S}"' },
  { name: 'src', detail: 'Image or module path', doc: 'File path for `<img src="...">` (supports `embed:file.png` to bundle inside PE `.rsrc`) or `<import src="...">`.', snippet: 'src="${1:image.png}"' },
  { name: 'placeholder', detail: 'Input placeholder hint', doc: 'Native Win32 cue banner (`EM_SETCUEBANNER`) on `<input>` and `<password>`.', snippet: 'placeholder="${1:Enter text...}"' },
  { name: 'disabled', detail: 'Disable control initially', doc: 'Disables interactive control at startup via `EnableWindow(hwnd, FALSE)`.', snippet: 'disabled' },
  { name: 'readonly', detail: 'Read-only text input', doc: 'Applies `EM_SETREADONLY` to `<input>`, `<password>`, or `<textarea>`.', snippet: 'readonly' },
  { name: 'x', detail: 'Logical 96-DPI X position', doc: 'Optional explicit X coordinate (auto-laid out if omitted).', snippet: 'x=${1:16}' },
  { name: 'y', detail: 'Logical 96-DPI Y position', doc: 'Optional explicit Y coordinate (auto-laid out if omitted).', snippet: 'y=${1:16}' },
  { name: 'w', detail: 'Logical 96-DPI width', doc: 'Optional explicit control width.', snippet: 'w=${1:200}' },
  { name: 'h', detail: 'Logical 96-DPI height', doc: 'Optional explicit control height.', snippet: 'h=${1:28}' },
  { name: 'width', detail: 'Window/control width', doc: 'Width in logical 96-DPI pixels.', snippet: 'width=${1:480}' },
  { name: 'height', detail: 'Window/control height', doc: 'Height in logical 96-DPI pixels.', snippet: 'height=${1:320}' },
  { name: 'tip', detail: 'Native Win32 tooltip', doc: 'Hover tooltip displayed by `tooltips_class32`.', snippet: 'tip="${1:Tooltip text}"' },
  { name: 'uac', detail: 'UAC manifest elevation level', doc: '`asInvoker` (default), `highest`, or `admin` (emits `W0110`).', snippet: 'uac="${1|asInvoker,highest,admin|}"' },
  { name: 'shield', detail: 'UAC shield button icon', doc: 'Applies `BCM_SETSHIELD` elevation icon to `<button>`.', snippet: 'shield' },
  { name: 'onclick', detail: 'Click handler', doc: 'JS expression or function call executed on click.', snippet: 'onclick="${1:onClick()}"' },
  { name: 'onchange', detail: 'Selection/value change handler', doc: 'Fired when selection or slider value changes.', snippet: 'onchange="${1:onChange()}"' },
  { name: 'oninput', detail: 'Live text edit handler (EN_CHANGE)', doc: 'Fired on every keystroke in `<input>`, `<password>`, or `<textarea>`.', snippet: 'oninput="${1:onInput()}"' },
  { name: 'ondblclick', detail: 'Double-click handler', doc: 'Fired on double-click in `<listbox>`, `<table>`, or `<tree>`.', snippet: 'ondblclick="${1:onDblClick()}"' },
  { name: 'onload', detail: 'Window load lifecycle hook', doc: 'Runs once after controls and menus are created.', snippet: 'onload="${1:init()}"' },
  { name: 'onclose', detail: 'Vetoable WM_CLOSE hook', doc: 'Call `event.preventDefault()` or `return false;` to cancel window close.', snippet: 'onclose="${1:onClose()}"' },
  { name: 'onunload', detail: 'WM_DESTROY cleanup hook', doc: 'Runs after all `<timer>` handles are killed, before `PostQuitMessage`.', snippet: 'onunload="${1:cleanup()}"' },
  { name: 'onresize', detail: 'WM_SIZE hook', doc: 'Fired on resize; read `event.width` and `event.height`.', snippet: 'onresize="${1:onResize()}"' },
  { name: 'onkeydown', detail: 'WM_KEYDOWN hook', doc: 'Read `event.key`, `event.ctrl`, `event.shift`, `event.alt`.', snippet: 'onkeydown="${1:onKey()}"' },
  { name: 'onfocus', detail: 'WM_SETFOCUS hook', doc: 'Fired when window gains keyboard focus.', snippet: 'onfocus="${1:onFocus()}"' },
  { name: 'onblur', detail: 'WM_KILLFOCUS hook', doc: 'Fired when window loses keyboard focus.', snippet: 'onblur="${1:onBlur()}"' },
  { name: 'ondrop', detail: 'Explorer file drop hook', doc: 'Enables `DragAcceptFiles`; dropped path available in `event.file`.', snippet: 'ondrop="${1:onDrop()}"' },
  { name: 'onstart', detail: 'Daemon start hook', doc: 'Runs once before the daemon tick loop.', snippet: 'onstart="${1:onStart()}"' },
  { name: 'ontick', detail: 'Timer / daemon tick hook', doc: 'Periodic handler.', snippet: 'ontick="${1:onTick()}"' },
  { name: 'onstop', detail: 'Daemon stop hook', doc: 'Runs cleanly on daemon/service shutdown.', snippet: 'onstop="${1:onStop()}"' }
];

export const WAML_MODULES: Record<string, DocEntry[]> = {
  env: [
    { name: 'args', detail: 'env.args(): string[]', doc: 'Returns UTF-8 command-line arguments parsed via Win32 `CommandLineToArgvW`.', snippet: 'args()' },
    { name: 'get', detail: 'env.get(name: string): string', doc: 'Reads a Windows environment variable (returns `""` if missing).', snippet: 'get("${1:PATH}")' }
  ],
  fs: [
    { name: 'exists', detail: 'fs.exists(path: string): bool', doc: 'Returns `true` if file or directory exists.' },
    { name: 'isDir', detail: 'fs.isDir(path: string): bool', doc: 'Returns `true` if path is a directory.' },
    { name: 'mkdir', detail: 'fs.mkdir(path: string): bool', doc: 'Creates a directory (`CreateDirectoryW`).' },
    { name: 'remove', detail: 'fs.remove(path: string): bool', doc: 'Deletes a file or empty directory.' },
    { name: 'listDir', detail: 'fs.listDir(path: string): string[]', doc: 'Lists directory entry names (skipping `.` and `..`).' },
    { name: 'read', detail: 'fs.read(path: string): string', doc: 'Reads entire UTF-8 file contents dynamically.' },
    { name: 'write', detail: 'fs.write(path: string, content: string): int', doc: 'Writes UTF-8 string to file.' }
  ],
  clipboard: [
    { name: 'set', detail: 'clipboard.set(text: string): bool', doc: 'Copies UTF-8 text to Windows clipboard as `CF_UNICODETEXT`.' },
    { name: 'get', detail: 'clipboard.get(): string', doc: 'Reads UTF-16LE Windows clipboard text as UTF-8.' }
  ],
  process: [
    { name: 'run', detail: 'process.run(cmd: string): string', doc: 'Executes a child command with hidden console and captures stdout + stderr.' },
    { name: 'exitCode', detail: 'process.exitCode(): int', doc: 'Returns the exit code of the last `process.run()` call.' }
  ],
  json: [
    { name: 'parse', detail: 'json.parse(str: string): map', doc: 'Parses RFC 8259 JSON object into a type-tagged Waml map.' },
    { name: 'parseArray', detail: 'json.parseArray(str: string): array', doc: 'Parses RFC 8259 JSON array.' },
    { name: 'stringify', detail: 'json.stringify(val: any): string', doc: 'Serializes map, array, string, int, float, bool, or null to JSON.' },
    { name: 'ok', detail: 'json.ok(): bool', doc: 'Returns `true` if the last `json.parse` succeeded.' },
    { name: 'getStr', detail: 'json.getStr(obj: map, key: string): string', doc: 'Reads string field (defaults to `""`).' },
    { name: 'getInt', detail: 'json.getInt(obj: map, key: string): int', doc: 'Reads integer field (truncates floats cleanly).' },
    { name: 'getFloat', detail: 'json.getFloat(obj: map, key: string): float', doc: 'Reads 64-bit IEEE-754 float field (widens ints cleanly).' },
    { name: 'getBool', detail: 'json.getBool(obj: map, key: string): bool', doc: 'Reads boolean field.' },
    { name: 'getObj', detail: 'json.getObj(obj: map, key: string): map', doc: 'Reads nested map object.' },
    { name: 'getArray', detail: 'json.getArray(obj: map, key: string): array', doc: 'Reads nested array.' },
    { name: 'has', detail: 'json.has(obj: map, key: string): bool', doc: 'Returns `true` if key exists.' }
  ],
  http: [
    { name: 'get', detail: 'http.get(url: string): string', doc: 'Performs HTTPS/HTTP GET via `winhttp.dll` with dynamic buffer.' },
    { name: 'post', detail: 'http.post(url: string, body: string[, ct]): string', doc: 'Performs HTTPS/HTTP POST request.' },
    { name: 'request', detail: 'http.request(method, url, body, ct): string', doc: 'Performs custom HTTP verb request (`PUT`, `PATCH`, `DELETE`, etc.).' },
    { name: 'setHeader', detail: 'http.setHeader(name: string, val: string)', doc: 'Appends a custom HTTP request header.' },
    { name: 'clearHeaders', detail: 'http.clearHeaders()', doc: 'Clears all custom HTTP request headers.' },
    { name: 'status', detail: 'http.status(): int', doc: 'Returns last HTTP response status code (e.g. `200`).' },
    { name: 'error', detail: 'http.error(): int', doc: 'Returns last WinHTTP/Win32 error code (`0` on success).' }
  ],
  db: [
    { name: 'open', detail: 'db.open(path: string): bool', doc: 'Opens SQLite3 database via `winsqlite3.dll` (supports `":memory:"`, WAL mode, foreign keys).' },
    { name: 'close', detail: 'db.close()', doc: 'Closes the active SQLite3 handle.' },
    { name: 'table', detail: 'db.table(name: string, schema: string): bool', doc: 'Creates table if not exists.' },
    { name: 'insert', detail: 'db.insert(table: string, row: map): int', doc: 'Parameterized type-tagged insert preventing SQL injection.' },
    { name: 'findAll', detail: 'db.findAll(table: string): array', doc: 'Returns array of row maps.' },
    { name: 'findById', detail: 'db.findById(table: string, id: int): map', doc: 'Finds a single row by primary key `id`.' },
    { name: 'deleteById', detail: 'db.deleteById(table: string, id: int): int', doc: 'Deletes row by `id`.' },
    { name: 'count', detail: 'db.count(table: string): int', doc: 'Counts rows in table.' },
    { name: 'exec', detail: 'db.exec(sql: string): bool', doc: 'Executes raw SQL statement.' },
    { name: 'query', detail: 'db.query(sql: string): array', doc: 'Runs SELECT query returning array of maps.' },
    { name: 'queryInt', detail: 'db.queryInt(sql: string): int', doc: 'Returns scalar integer from first column.' },
    { name: 'queryText', detail: 'db.queryText(sql: string): string', doc: 'Returns scalar text from first column.' },
    { name: 'getText', detail: 'db.getText(row: map, col: string): string', doc: 'Reads column string from row map.' },
    { name: 'getInt', detail: 'db.getInt(row: map, col: string): int', doc: 'Reads column integer from row map.' },
    { name: 'prepare', detail: 'db.prepare(sql: string): ptr', doc: 'Prepares a parameterized `sqlite3_stmt*`.' },
    { name: 'bindInt', detail: 'db.bindInt(stmt: ptr, idx: int, val: int)', doc: 'Binds 64-bit integer to 1-based parameter.' },
    { name: 'bindText', detail: 'db.bindText(stmt: ptr, idx: int, val: string)', doc: 'Binds UTF-8 text to 1-based parameter.' },
    { name: 'bindNull', detail: 'db.bindNull(stmt: ptr, idx: int)', doc: 'Binds SQL NULL.' },
    { name: 'step', detail: 'db.step(stmt: ptr): int', doc: 'Steps prepared statement (`100` = ROW, `101` = DONE).' },
    { name: 'colInt', detail: 'db.colInt(stmt: ptr, col: int): int', doc: 'Reads 0-based integer column.' },
    { name: 'colText', detail: 'db.colText(stmt: ptr, col: int): string', doc: 'Reads 0-based text column.' },
    { name: 'colCount', detail: 'db.colCount(stmt: ptr): int', doc: 'Returns column count.' },
    { name: 'finalize', detail: 'db.finalize(stmt: ptr)', doc: 'Finalizes and frees prepared statement.' },
    { name: 'begin', detail: 'db.begin()', doc: 'Begins an IMMEDIATE transaction.' },
    { name: 'commit', detail: 'db.commit()', doc: 'Commits active transaction.' },
    { name: 'rollback', detail: 'db.rollback()', doc: 'Rolls back active transaction.' },
    { name: 'lastId', detail: 'db.lastId(): int', doc: 'Returns `sqlite3_last_insert_rowid`.' },
    { name: 'changes', detail: 'db.changes(): int', doc: 'Returns rows modified by last statement.' },
    { name: 'version', detail: 'db.version(): int', doc: 'Reads `PRAGMA user_version`.' },
    { name: 'setVersion', detail: 'db.setVersion(v: int)', doc: 'Sets `PRAGMA user_version`.' },
    { name: 'error', detail: 'db.error(): string', doc: 'Returns last `sqlite3_errmsg`.' }
  ],
  task: [
    { name: 'run', detail: 'task.run(workFn, doneFn)', doc: 'Runs `workFn` on a Win32 worker thread and marshals `doneFn(result)` onto the UI thread via `WM_APP+1`.' },
    { name: 'spawn', detail: 'task.spawn(workFn): int', doc: 'Spawns a joinable Win32 worker thread with its own Hoard/TLS Hanson arena.' },
    { name: 'join', detail: 'task.join(handle: int): int', doc: 'Waits for spawned worker and returns integer result.' },
    { name: 'joinStr', detail: 'task.joinStr(handle: int): string', doc: 'Waits for spawned worker and returns string result.' },
    { name: 'active', detail: 'task.active(): int', doc: 'Atomic count of currently running worker threads.' },
    { name: 'sleep', detail: 'task.sleep(ms: int)', doc: 'Sleeps current thread for `ms` milliseconds.' }
  ],
  arena: [
    { name: 'reset', detail: 'arena.reset()', doc: 'Rewinds current thread\'s Hoard/TLS Hanson arena slabs in O(1).' },
    { name: 'used', detail: 'arena.used(): int', doc: 'Total bytes currently allocated in current thread\'s arena.' },
    { name: 'slabs', detail: 'arena.slabs(): int', doc: 'Number of 64 KB slabs allocated in current thread\'s arena.' },
    { name: 'resets', detail: 'arena.resets(): int', doc: 'Number of arena resets performed.' }
  ],
  mem: [
    { name: 'alloc', detail: 'mem.alloc(bytes: int): ptr', doc: 'Allocates zeroed memory on `G_HEAP`.' },
    { name: 'free', detail: 'mem.free(p: ptr)', doc: 'Frees heap block.' },
    { name: 'copy', detail: 'mem.copy(dst: ptr, src: ptr, n: int)', doc: 'Copies `n` bytes.' },
    { name: 'read8', detail: 'mem.read8(p: ptr, off: int): int', doc: 'Reads unsigned byte.' },
    { name: 'write8', detail: 'mem.write8(p: ptr, off: int, v: int)', doc: 'Writes byte.' },
    { name: 'read64', detail: 'mem.read64(p: ptr, off: int): int', doc: 'Reads 64-bit qword.' },
    { name: 'write64', detail: 'mem.write64(p: ptr, off: int, v: int)', doc: 'Writes 64-bit qword.' },
    { name: 'allocs', detail: 'mem.allocs(): int', doc: 'Live `mem.alloc` counter.' },
    { name: 'freeArr', detail: 'mem.freeArr(a: array)', doc: 'Explicitly frees a Waml array and its owned strings.' },
    { name: 'freeMap', detail: 'mem.freeMap(m: map)', doc: 'Explicitly frees a Waml hash map and its owned entries.' },
    { name: 'liveStrings', detail: 'mem.liveStrings(): int', doc: 'Live heap string variable counter for Perceus drop verification.' }
  ],
  ffi: [
    { name: 'open', detail: 'ffi.open(dll: string): ptr', doc: 'Loads DLL via `LoadLibraryA`.' },
    { name: 'sym', detail: 'ffi.sym(hDll: ptr, name: string): ptr', doc: 'Resolves export via `GetProcAddress`.' },
    { name: 'call', detail: 'ffi.call(fnPtr: ptr, ...args): int', doc: 'Invokes native Win64 ABI C function dynamically.' },
    { name: 'cstr', detail: 'ffi.cstr(s: string): ptr', doc: 'Returns raw UTF-8 C-string pointer.' },
    { name: 'close', detail: 'ffi.close(hDll: ptr)', doc: 'Unloads DLL via `FreeLibrary`.' }
  ],
  uac: [
    { name: 'isElevated', detail: 'uac.isElevated(): bool', doc: 'Checks current process token elevation via `GetTokenInformation`.' },
    { name: 'elevate', detail: 'uac.elevate(): bool', doc: 'Relaunches current executable with `runas` UAC prompt.' },
    { name: 'runAs', detail: 'uac.runAs(exe: string, args: string): bool', doc: 'Launches target program elevated via `ShellExecuteW("runas")`.' }
  ],
  daemon: [
    { name: 'singleInstance', detail: 'daemon.singleInstance(name: string): bool', doc: 'Enforces single instance via named Win32 mutex.' },
    { name: 'tray', detail: 'daemon.tray(tip: string)', doc: 'Registers system tray icon (`Shell_NotifyIconA`).' },
    { name: 'notify', detail: 'daemon.notify(title: string, msg: string)', doc: 'Shows Windows tray balloon notification.' },
    { name: 'removeTray', detail: 'daemon.removeTray()', doc: 'Removes system tray icon.' },
    { name: 'log', detail: 'daemon.log(msg: string)', doc: 'Appends timestamped line via `FILE_APPEND_DATA`.' },
    { name: 'sleep', detail: 'daemon.sleep(ms: int)', doc: 'Sleeps daemon loop.' },
    { name: 'stop', detail: 'daemon.stop()', doc: 'Requests graceful daemon stop (triggers `onstop`).' },
    { name: 'running', detail: 'daemon.running(): bool', doc: 'Returns `true` while daemon has not been asked to stop.' },
    { name: 'isService', detail: 'daemon.isService(): bool', doc: 'Returns `true` when running under Windows SCM.' },
    { name: 'install', detail: 'daemon.install(name, disp)', doc: 'Installs executable as a Windows Service.' },
    { name: 'uninstall', detail: 'daemon.uninstall(name)', doc: 'Removes Windows Service registration.' }
  ],
  event: [
    { name: 'key', detail: 'event.key: int', doc: 'Virtual-key code (`VK_*`) during `onkeydown`.' },
    { name: 'ctrl', detail: 'event.ctrl: bool', doc: '`true` if Ctrl key is pressed.' },
    { name: 'shift', detail: 'event.shift: bool', doc: '`true` if Shift key is pressed.' },
    { name: 'alt', detail: 'event.alt: bool', doc: '`true` if Alt key is pressed.' },
    { name: 'width', detail: 'event.width: int', doc: 'New client width during `onresize`.' },
    { name: 'height', detail: 'event.height: int', doc: 'New client height during `onresize`.' },
    { name: 'file', detail: 'event.file: string', doc: 'Dropped UTF-8 file path during `ondrop`.' },
    { name: 'preventDefault', detail: 'event.preventDefault()', doc: 'Vetoes `WM_CLOSE` inside `onclose`.' }
  ],
  Math: [
    { name: 'random', detail: 'Math.random([max: int]): int', doc: 'Fast PRNG integer in `[0, max)`.' },
    { name: 'sqrt', detail: 'Math.sqrt(x: float): float', doc: 'Hardware SSE2 `sqrtsd` square root.' },
    { name: 'abs', detail: 'Math.abs(x: int | float)', doc: 'Absolute value for integer or binary64 float.' },
    { name: 'floor', detail: 'Math.floor(x: float): float', doc: 'Largest integer <= `x` (SSE2).' },
    { name: 'ceil', detail: 'Math.ceil(x: float): float', doc: 'Smallest integer >= `x` (SSE2).' },
    { name: 'round', detail: 'Math.round(x: float): float', doc: 'Nearest integer (`floor(x + 0.5)`).' },
    { name: 'sin', detail: 'Math.sin(rad: float): float', doc: 'SSE2 range-reduced sine (< 6e-12 error).' },
    { name: 'cos', detail: 'Math.cos(rad: float): float', doc: 'SSE2 range-reduced cosine.' }
  ],
  Date: [
    { name: 'now', detail: 'Date.now(): int', doc: 'Monotonic milliseconds (`GetTickCount64`).' }
  ],
  console: [
    { name: 'log', detail: 'console.log(msg: any)', doc: 'Writes UTF-8 line to stdout.' }
  ],
  window: [
    { name: 'title', detail: 'window.title = string', doc: 'Updates native main window title via `SetWindowTextW`.' }
  ],
  document: [
    { name: 'title', detail: 'document.title = string', doc: 'Alias for `window.title`.' }
  ],
  crypto: [
    { name: 'sha256', detail: 'crypto.sha256(data: string): string', doc: 'Returns 64-char lowercase hex SHA-256 digest via Windows CNG (`bcrypt.dll`).' },
    { name: 'hmacSha256', detail: 'crypto.hmacSha256(key: string, data: string): string', doc: 'Returns 64-char lowercase hex HMAC-SHA256 digest via Windows CNG.' },
    { name: 'randomHex', detail: 'crypto.randomHex(bytes: int): string', doc: 'Cryptographically secure random hex string (`BCryptGenRandom`, 1..256 bytes).' },
    { name: 'protect', detail: 'crypto.protect(plaintext: string): string', doc: 'Encrypts UTF-8 text for the current Windows user via DPAPI (`CryptProtectData`).' },
    { name: 'unprotect', detail: 'crypto.unprotect(hexCipher: string): string', doc: 'Decrypts a hex DPAPI ciphertext produced by `crypto.protect()`.' }
  ],
  reg: [
    { name: 'getStr', detail: 'reg.getStr(keyPath: string, name: string): string', doc: 'Reads a Unicode `REG_SZ` value from Windows Registry (`HKCU\\`, `HKLM\\`, `HKCR\\`, `HKU\\`).' },
    { name: 'setStr', detail: 'reg.setStr(keyPath: string, name: string, val: string): bool', doc: 'Creates/writes a Unicode `REG_SZ` value in Windows Registry.' },
    { name: 'getInt', detail: 'reg.getInt(keyPath: string, name: string): int', doc: 'Reads a `REG_DWORD`/`REG_QWORD` integer from Windows Registry.' },
    { name: 'setInt', detail: 'reg.setInt(keyPath: string, name: string, val: int): bool', doc: 'Creates/writes a `REG_DWORD` integer in Windows Registry.' },
    { name: 'del', detail: 'reg.del(keyPath: string, name?: string): bool', doc: 'Deletes a Registry value, or deletes the empty subkey when `name` is empty.' }
  ],
  sys: [
    { name: 'cpuCount', detail: 'sys.cpuCount(): int', doc: 'Logical CPU processor count (`GetSystemInfo`).' },
    { name: 'ramTotalMB', detail: 'sys.ramTotalMB(): int', doc: 'Total physical RAM in MB (`GlobalMemoryStatusEx`).' },
    { name: 'ramFreeMB', detail: 'sys.ramFreeMB(): int', doc: 'Available physical RAM in MB (`GlobalMemoryStatusEx`).' },
    { name: 'screenWidth', detail: 'sys.screenWidth(): int', doc: 'Primary monitor width in pixels.' },
    { name: 'screenHeight', detail: 'sys.screenHeight(): int', doc: 'Primary monitor height in pixels.' },
    { name: 'uptimeMs', detail: 'sys.uptimeMs(): int', doc: 'System uptime in milliseconds (`GetTickCount64`).' },
    { name: 'userName', detail: 'sys.userName(): string', doc: 'Current Windows user account name (`GetUserNameW`).' },
    { name: 'computerName', detail: 'sys.computerName(): string', doc: 'Windows machine hostname (`GetComputerNameW`).' },
    { name: 'knownFolder', detail: 'sys.knownFolder(name: string): string', doc: 'Resolves `"desktop"`, `"documents"`, `"downloads"`, `"appdata"`, `"localappdata"`, `"temp"`, `"profile"`, or `"programdata"`.' }
  ],
  time: [
    { name: 'unix', detail: 'time.unix(): int', doc: 'UTC Unix epoch timestamp in seconds.' },
    { name: 'nowMs', detail: 'time.nowMs(): int', doc: 'UTC Unix epoch timestamp in milliseconds.' },
    { name: 'iso', detail: 'time.iso(): string', doc: 'Local ISO-8601 timestamp (`YYYY-MM-DDTHH:MM:SS`).' },
    { name: 'year', detail: 'time.year(): int', doc: 'Current local year.' },
    { name: 'month', detail: 'time.month(): int', doc: 'Current local month (1..12).' },
    { name: 'day', detail: 'time.day(): int', doc: 'Current local day of month (1..31).' },
    { name: 'hour', detail: 'time.hour(): int', doc: 'Current local hour (0..23).' },
    { name: 'minute', detail: 'time.minute(): int', doc: 'Current local minute (0..59).' },
    { name: 'second', detail: 'time.second(): int', doc: 'Current local second (0..59).' },
    { name: 'sleep', detail: 'time.sleep(ms: int): void', doc: 'Suspends current thread for `ms` milliseconds.' }
  ],
  path: [
    { name: 'join', detail: 'path.join(a: string, b: string): string', doc: 'Joins two Windows path segments cleanly without duplicate separators.' },
    { name: 'dir', detail: 'path.dir(p: string): string', doc: 'Returns the parent directory of `p`.' },
    { name: 'base', detail: 'path.base(p: string): string', doc: 'Returns the filename component of `p`.' },
    { name: 'ext', detail: 'path.ext(p: string): string', doc: 'Returns the file extension including `.` (or `""`).' }
  ]
};

export const CANVAS_METHODS: DocEntry[] = [
  { name: 'clear', detail: 'canvas.clear([rgb: int])', doc: 'Clears off-screen backbuffer to RGB hex color `0xRRGGBB` (default `0xFFFFFF`).', snippet: 'clear(${1:0x1E1E2E})' },
  { name: 'fillRect', detail: 'canvas.fillRect(x, y, w, h, rgb)', doc: 'Draws a filled rectangle in RGB hex `0xRRGGBB`.', snippet: 'fillRect(${1:10}, ${2:10}, ${3:100}, ${4:60}, ${5:0x89B4FA})' },
  { name: 'drawRect', detail: 'canvas.drawRect(x, y, w, h, rgb)', doc: 'Draws a 1 px stroked rectangle outline.', snippet: 'drawRect(${1:10}, ${2:10}, ${3:100}, ${4:60}, ${5:0xCDD6F4})' },
  { name: 'drawLine', detail: 'canvas.drawLine(x1, y1, x2, y2, rgb)', doc: 'Draws a 2 px line from `(x1, y1)` to `(x2, y2)`.', snippet: 'drawLine(${1:0}, ${2:0}, ${3:100}, ${4:100}, ${5:0xA6E3A1})' },
  { name: 'fillCircle', detail: 'canvas.fillCircle(cx, cy, r, rgb)', doc: 'Draws a filled circle centered at `(cx, cy)` with radius `r`.', snippet: 'fillCircle(${1:80}, ${2:80}, ${3:30}, ${4:0xF38BA8})' },
  { name: 'drawText', detail: 'canvas.drawText(x, y, text, rgb)', doc: 'Draws UTF-16LE text with transparent background using `DrawTextW`.', snippet: 'drawText(${1:16}, ${2:16}, "${3:Hello}", ${4:0xF9E2AF})' },
  { name: 'drawImage', detail: 'canvas.drawImage(x, y, w, h, path)', doc: 'Loads and draws a PNG/JPG/BMP onto the canvas via `gdiplus.dll` (supports `embed:asset.png` bundled in PE `.rsrc`).', snippet: 'drawImage(${1:0}, ${2:0}, ${3:64}, ${4:64}, "${5:img.png}")' }
];

export const CTRL_COMMON_MEMBERS: DocEntry[] = [
  { name: 'text', detail: 'ctrl.text: string', doc: 'Get or set control UTF-16LE window text.' },
  { name: 'value', detail: 'ctrl.value: string | int', doc: 'Get or set text or numeric control value.' },
  { name: 'checked', detail: 'ctrl.checked: bool', doc: 'Checkbox / radio button state.' },
  { name: 'index', detail: 'ctrl.index: int', doc: 'Selected item index for `<select>`, `<listbox>`, `<tabs>`.' },
  { name: 'add', detail: 'ctrl.add(item: string)', doc: 'Appends an item to `<listbox>`, `<select>`, `<tabs>`, `<tree>`, or `<table>`.' },
  { name: 'remove', detail: 'ctrl.remove(index: int)', doc: 'Deletes item at `index`.' },
  { name: 'clear', detail: 'ctrl.clear()', doc: 'Removes all items from a list/combo/tab/tree/table.' },
  { name: 'show', detail: 'ctrl.show()', doc: 'Shows the control (`SW_SHOW`).' },
  { name: 'hide', detail: 'ctrl.hide()', doc: 'Hides the control (`SW_HIDE`).' },
  { name: 'enable', detail: 'ctrl.enable()', doc: 'Enables user input.' },
  { name: 'disable', detail: 'ctrl.disable()', doc: 'Disables user input.' },
  { name: 'focus', detail: 'ctrl.focus()', doc: 'Moves keyboard focus to control.' },
  { name: 'tip', detail: 'ctrl.tip(text: string)', doc: 'Attaches a native Win32 tooltip.' }
];

export const STRING_METHODS: DocEntry[] = [
  { name: 'length', detail: 'str.length: int', doc: 'Byte length of string (`lstrlenA`).' },
  { name: 'trim', detail: 'str.trim(): string', doc: 'Strips leading and trailing whitespace.' },
  { name: 'toLowerCase', detail: 'str.toLowerCase(): string', doc: 'ASCII lowercase copy (arena-allocated).' },
  { name: 'toUpperCase', detail: 'str.toUpperCase(): string', doc: 'ASCII uppercase copy (arena-allocated).' },
  { name: 'contains', detail: 'str.contains(sub: string): bool', doc: 'Returns `true` if `sub` occurs in string.' },
  { name: 'startsWith', detail: 'str.startsWith(pre: string): bool', doc: 'Prefix check.' },
  { name: 'endsWith', detail: 'str.endsWith(suf: string): bool', doc: 'Suffix check.' },
  { name: 'indexOf', detail: 'str.indexOf(sub: string): int', doc: 'First byte index of `sub`, or `-1`.' },
  { name: 'slice', detail: 'str.slice(start[, end]): string', doc: 'Substring supporting negative indices.' },
  { name: 'replace', detail: 'str.replace(old, new): string', doc: 'Replaces all occurrences of `old` with `new`.' },
  { name: 'split', detail: 'str.split(sep: string): string[]', doc: 'Splits string into a typed `string[]` array.' }
];

export const ARRAY_METHODS: DocEntry[] = [
  { name: 'length', detail: 'arr.length: int', doc: 'Element count.' },
  { name: 'push', detail: 'arr.push(val)', doc: 'Appends value (heap-copies strings).' },
  { name: 'pop', detail: 'arr.pop()', doc: 'Removes and returns last element.' },
  { name: 'clear', detail: 'arr.clear()', doc: 'Resets array count to 0.' },
  { name: 'getStr', detail: 'arr.getStr(i: int): string', doc: 'Typed string read for untyped `array`.' }
];

export const MAP_METHODS: DocEntry[] = [
  { name: 'size', detail: 'map.size: int', doc: 'Number of active keys.' },
  { name: 'set', detail: 'map.set(key: string, val)', doc: 'O(1) FNV-1a insert/update with auto-resize.' },
  { name: 'get', detail: 'map.get(key: string)', doc: 'O(1) lookup (returns `0` if missing).' },
  { name: 'has', detail: 'map.has(key: string): bool', doc: 'Returns `true` if key exists.' },
  { name: 'delete', detail: 'map.delete(key: string)', doc: 'Tombstone deletion with string cleanup.' },
  { name: 'clear', detail: 'map.clear()', doc: 'Clears all map entries.' }
];

export const WAML_BUILTINS: DocEntry[] = [
  { name: 'alert', detail: 'alert(msg[, title])', doc: 'Win32 MessageBox info dialog.' },
  { name: 'warn', detail: 'warn(msg[, title])', doc: 'Warning MessageBox (`MB_ICONWARNING`).' },
  { name: 'error', detail: 'error(msg[, title])', doc: 'Error MessageBox (`MB_ICONERROR`).' },
  { name: 'confirm', detail: 'confirm(msg[, title]): bool', doc: 'Yes/No confirmation dialog.' },
  { name: 'confirmCancel', detail: 'confirmCancel(msg[, title]): int', doc: 'Yes (`1`), No (`0`), Cancel (`-1`).' },
  { name: 'retryCancel', detail: 'retryCancel(msg[, title]): bool', doc: 'Retry/Cancel dialog.' },
  { name: 'prompt', detail: 'prompt(msg[, default[, title]]): string', doc: 'Native modal text prompt.' },
  { name: 'openFile', detail: 'openFile(): string', doc: 'Native Windows Open File dialog.' },
  { name: 'saveFile', detail: 'saveFile(): string', doc: 'Native Windows Save File dialog.' },
  { name: 'pickFolder', detail: 'pickFolder([title]): string', doc: 'Native folder browser dialog.' },
  { name: 'pickColor', detail: 'pickColor(): int', doc: 'Native color picker returning COLORREF.' },
  { name: 'pickFont', detail: 'pickFont(): string', doc: 'Native font chooser returning font family name.' },
  { name: 'readFile', detail: 'readFile(path: string): string', doc: 'Reads UTF-8 file with dynamic sizing.' },
  { name: 'writeFile', detail: 'writeFile(path: string, text: string): int', doc: 'Writes UTF-8 file.' },
  { name: 'openUrl', detail: 'openUrl(url: string)', doc: 'Opens URL or file via `ShellExecuteW`.' },
  { name: 'Number', detail: 'Number(x): int', doc: 'Converts string or float to 64-bit integer.' },
  { name: 'Float', detail: 'Float(x): float', doc: 'Converts string or int to 64-bit IEEE-754 SSE2 `float`.' },
  { name: 'String', detail: 'String(x): string', doc: 'Formats int or float into a UTF-8 string.' },
  { name: 'close', detail: 'close()', doc: 'Destroys the main Win32 window.' },
  { name: 'exit', detail: 'exit([code: int])', doc: 'Terminates process with exit code.' },
  { name: 'beep', detail: 'beep()', doc: 'Plays default Windows `MessageBeep`.' },
  { name: 'stopTimer', detail: 'stopTimer([id: int])', doc: 'Stops Win32 timer via `KillTimer`.' }
];

export const WAML_TYPES: DocEntry[] = [
  { name: 'int', detail: '64-bit signed integer', doc: 'Native x86-64 `i64` integer (`int`, `i64`, `number`).' },
  { name: 'float', detail: '64-bit IEEE-754 SSE2 double', doc: 'Native binary64 floating point (`float`, `f64`, `double`). Widens `int` automatically.' },
  { name: 'string', detail: 'UTF-8 dynamic string', doc: 'Heap/arena-managed UTF-8 string (auto-converted to UTF-16LE for Win32 `*W` APIs).' },
  { name: 'bool', detail: 'Boolean (`true` / `false`)', doc: 'Boolean value (`bool`, `boolean`).' },
  { name: 'string[]', detail: 'Typed string array', doc: 'Propagates `string` element type on `arr[i]` indexing.' },
  { name: 'int[]', detail: 'Typed int array', doc: 'Propagates `int` element type on `arr[i]` indexing.' },
  { name: 'float[]', detail: 'Typed float array', doc: 'Propagates `float` element type on `arr[i]` indexing.' },
  { name: 'bool[]', detail: 'Typed bool array', doc: 'Propagates `bool` element type on `arr[i]` indexing.' },
  { name: 'array', detail: 'Dynamic type-tagged array', doc: 'Dynamic array supporting mixed tags and `.push`/`.pop`/`.getStr`.' },
  { name: 'map', detail: 'O(1) FNV-1a hash map', doc: 'Auto-resizing open-addressed hash map with type-tagged values.' },
  { name: 'ptr', detail: 'Raw 64-bit pointer / handle', doc: 'Win32 `HWND`, `HMODULE`, `sqlite3_stmt*`, or `mem.alloc()` pointer.' }
];

// Mirrors src/defs.inc 17-bit per-control attribute capability schema (Visser 2008 / WebDSL)
export const ATTR_CAP_BIT: Record<string, number> = {
  id: 0,
  x: 1, y: 1, w: 1, h: 1, left: 1, top: 1, width: 1, height: 1,
  anchor: 2, flex: 2,
  tip: 3, tooltip: 3,
  text: 4, title: 4, label: 4,
  value: 5,
  checked: 6,
  shield: 7,
  src: 8,
  type: 9,
  onclick: 10,
  onchange: 11, onselect: 11,
  oninput: 12,
  ondblclick: 13,
  placeholder: 14,
  disabled: 15,
  readonly: 16
};

const BASE_CAP = 0x000F; // ID | GEOM | LAYOUT | TIP
export const TAG_CAP_MASKS: Record<string, number> = {
  label: BASE_CAP | 0x0010, p: BASE_CAP | 0x0010, span: BASE_CAP | 0x0010, lbl: BASE_CAP | 0x0010,
  button: BASE_CAP | 0x0010 | 0x0080 | 0x0400 | 0x8000, btn: BASE_CAP | 0x0010 | 0x0080 | 0x0400 | 0x8000,
  input: BASE_CAP | 0x0010 | 0x0020 | 0x0200 | 0x0800 | 0x1000 | 0x4000 | 0x8000 | 0x10000,
  password: BASE_CAP | 0x0010 | 0x0020 | 0x0800 | 0x1000 | 0x4000 | 0x8000 | 0x10000,
  textarea: BASE_CAP | 0x0010 | 0x0020 | 0x0800 | 0x1000 | 0x8000 | 0x10000,
  memo: BASE_CAP | 0x0010 | 0x0020 | 0x0800 | 0x1000 | 0x8000 | 0x10000,
  checkbox: BASE_CAP | 0x0010 | 0x0040 | 0x0400 | 0x0800 | 0x8000,
  radio: BASE_CAP | 0x0010 | 0x0040 | 0x0400 | 0x0800 | 0x8000,
  progress: BASE_CAP | 0x0020,
  slider: BASE_CAP | 0x0020 | 0x0800 | 0x8000, range: BASE_CAP | 0x0020 | 0x0800 | 0x8000,
  listbox: BASE_CAP | 0x0020 | 0x0800 | 0x2000 | 0x8000,
  select: BASE_CAP | 0x0020 | 0x0800 | 0x8000, dropdown: BASE_CAP | 0x0020 | 0x0800 | 0x8000,
  group: BASE_CAP | 0x0010, fieldset: BASE_CAP | 0x0010,
  hr: 0x0007, divider: 0x0007,
  scrollbar: BASE_CAP | 0x0020 | 0x0800 | 0x8000,
  statusbar: 0x0011,
  tabs: BASE_CAP | 0x0020 | 0x0800 | 0x8000,
  spinner: 0x8021,
  datepicker: BASE_CAP | 0x0020 | 0x0800 | 0x8000,
  calendar: BASE_CAP | 0x0800 | 0x8000,
  tree: BASE_CAP | 0x0800 | 0x2000 | 0x8000,
  table: BASE_CAP | 0x0800 | 0x2000 | 0x8000, listview: BASE_CAP | 0x0800 | 0x2000 | 0x8000,
  a: BASE_CAP | 0x0010 | 0x0400 | 0x8000, link: BASE_CAP | 0x0010 | 0x0400 | 0x8000,
  ip: BASE_CAP | 0x0020 | 0x8000,
  hotkey: BASE_CAP | 0x0020 | 0x8000,
  img: BASE_CAP | 0x0100, image: BASE_CAP | 0x0100,
  canvas: BASE_CAP
};

const ROOT_TAG_ATTRS: Record<string, Set<string>> = {
  window: new Set(['title', 'width', 'height', 'w', 'h', 'resizable', 'theme', 'uac', 'onload', 'onclose', 'onunload', 'onresize', 'onkeydown', 'onfocus', 'onblur', 'ondrop']),
  dialog: new Set(['id', 'title', 'width', 'height', 'w', 'h']),
  daemon: new Set(['title', 'uac', 'onstart', 'ontick', 'onstop']),
  service: new Set(['title', 'uac', 'onstart', 'ontick', 'onstop']),
  menu: new Set(['title']),
  item: new Set(['title', 'text', 'shortcut', 'onclick']),
  timer: new Set(['ontick']),
  import: new Set(['src'])
};

export function filterAttrsForTag(tagName: string, compilerCaps?: number): DocEntry[] {
  const tag = tagName.toLowerCase();
  if (ROOT_TAG_ATTRS[tag]) {
    const allowed = ROOT_TAG_ATTRS[tag];
    return WAML_ATTRS.filter((a) => allowed.has(a.name));
  }
  const mask = compilerCaps !== undefined ? compilerCaps : TAG_CAP_MASKS[tag];
  if (mask === undefined) return WAML_ATTRS;
  return WAML_ATTRS.filter((a) => {
    const bit = ATTR_CAP_BIT[a.name];
    return bit !== undefined && ((mask & (1 << bit)) !== 0);
  });
}
