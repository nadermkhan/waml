export interface SpecItem {
  label: string;
  value: string;
  note: string;
}

export interface CliFlag {
  flag: string;
  desc: string;
}

export interface ControlItem {
  tag: string;
  aliases: string;
  win32: string;
  attrs: string;
  group: 'root' | 'standard' | 'comctl6';
}

export interface DiagItem {
  code: string;
  kind: 'error' | 'warning';
  category: 'Lexer' | 'HTML' | 'JS / DOM' | 'Type & Null' | 'Modules & Resources' | 'Lint / Safety';
  summary: string;
}

export interface ResearchRef {
  id: number;
  authors: string;
  year: string;
  title: string;
  venue: string;
  usage: string;
}

export interface FaqItem {
  q: string;
  a: string;
}

export interface NavItem {
  id: string;
  label: string;
  group: string;
}

export const NAV_ITEMS: NavItem[] = [
  { id: 'overview', label: 'Overview', group: 'Manual' },
  { id: 'quickstart', label: 'Quick Start', group: 'Manual' },
  { id: 'cli', label: 'CLI Flags', group: 'Manual' },
  { id: 'controls', label: 'HTML Controls (24)', group: 'Language' },
  { id: 'script', label: 'Script & Types', group: 'Language' },
  { id: 'ffi-dialogs', label: 'Dialogs & C FFI', group: 'Runtime' },
  { id: 'daemons-uac', label: 'Daemons & UAC', group: 'Runtime' },
  { id: 'diagnostics', label: 'Diagnostics (36)', group: 'Compiler' },
  { id: 'research', label: 'Research Papers', group: 'Compiler' },
  { id: 'faq', label: 'FAQ', group: 'Reference' },
];

export const SPECS: SpecItem[] = [
  { label: 'Compiler', value: '125,952 B', note: 'FASM x86-64, zero external linker' },
  { label: 'Binary Size', value: '28–39 KB', note: '15 compiled PE64 examples' },
  { label: 'UI Layer', value: 'Win32 + CC6', note: '24 native controls, no WebView' },
  { label: 'Unicode', value: 'UTF-16LE *W', note: 'GUI *W APIs + CP65001 console' },
  { label: 'DPI Mode', value: 'PerMonitorV2', note: 'Live WM_DPICHANGED rescaling' },
  { label: 'Hardening', value: 'ASLR + NX', note: 'PE32+ CheckSum, VEH crash handler' },
  { label: 'Diagnostics', value: '27E / 9W', note: 'Toulmin layout + Levenshtein' },
  { label: 'Author', value: 'Nader M. Khan', note: 'v3.0 production emitter' },
];

export const CLI_FLAGS: CliFlag[] = [
  { flag: '-o <file>', desc: 'Output PE64 executable path (defaults to replacing .waml with .exe).' },
  { flag: '--cli', desc: 'Emit Console subsystem executable instead of GUI.' },
  { flag: '--icon <file.ico>', desc: 'Embed custom Windows .ico (RT_ICON, RT_GROUP_ICON, WNDCLASSEX).' },
  { flag: '--app <name>', desc: 'Set PE ProductName, InternalName, and Manifest identity.' },
  { flag: '--ver <a.b.c.d>', desc: 'Set PE FileVersion, ProductVersion, and VS_FIXEDFILEINFO.' },
  { flag: '--author <name>', desc: 'Set PE CompanyName and LegalCopyright.' },
  { flag: '--desc <text>', desc: 'Set PE FileDescription and Manifest description.' },
  { flag: '--uac <level>', desc: 'Manifest level: asInvoker (default), highest, or admin.' },
  { flag: '--daemon', desc: 'Build headless background daemon (GUI subsystem, zero console).' },
  { flag: '--check, -c', desc: 'Run type, null, and safety analysis without emitting a binary.' },
  { flag: '--debug, -d', desc: 'Dump control tree, symbol table, function table, and PE64 map.' },
  { flag: '--Werror', desc: 'Promote all warnings to errors; abort without writing .exe.' },
  { flag: '--no-warn', desc: 'Suppress warning output while still reporting errors.' },
  { flag: '--color / --no-color', desc: 'Force ANSI VT100 diagnostic colors on or off.' },
  { flag: '--about, -v', desc: 'Print compiler version, features, and author credits.' },
];

export const CONTROLS: ControlItem[] = [
  { tag: '<window>', aliases: '—', win32: 'Top-level HWND', attrs: 'title, width/w, height/h, resizable, uac, icon, app, ver, author, desc, onload', group: 'root' },
  { tag: '<daemon>', aliases: '—', win32: 'Headless daemon', attrs: 'name, interval/ms, ontick, tray, uac, icon, app, ver', group: 'root' },
  { tag: '<service>', aliases: '—', win32: 'Win32 SCM Service', attrs: 'name, interval/ms, ontick, uac, icon, app, ver', group: 'root' },
  { tag: '<label>', aliases: '<p>, <span>', win32: 'STATIC', attrs: 'id, text, x, y, w, h', group: 'standard' },
  { tag: '<button>', aliases: '<btn>', win32: 'BUTTON', attrs: 'id, text, shield (UAC), onclick, tip', group: 'standard' },
  { tag: '<input>', aliases: '—', win32: 'EDIT (single-line)', attrs: 'id, value, type, tip', group: 'standard' },
  { tag: '<password>', aliases: '<input type="password">', win32: 'EDIT (ES_PASSWORD)', attrs: 'id, value, x, y, w, h', group: 'standard' },
  { tag: '<textarea>', aliases: '<memo>', win32: 'EDIT (multiline)', attrs: 'id, value, x, y, w, h', group: 'standard' },
  { tag: '<checkbox>', aliases: '<input type="checkbox">', win32: 'BUTTON (checkbox)', attrs: 'id, checked, onchange', group: 'standard' },
  { tag: '<radio>', aliases: '<input type="radio">', win32: 'BUTTON (radio)', attrs: 'id, checked, onclick', group: 'standard' },
  { tag: '<group>', aliases: '<fieldset>', win32: 'BUTTON (groupbox)', attrs: 'title, x, y, w, h', group: 'standard' },
  { tag: '<hr>', aliases: '<divider>', win32: 'STATIC (etched)', attrs: 'x, y, w, h', group: 'standard' },
  { tag: '<select>', aliases: '<dropdown>', win32: 'COMBOBOX', attrs: 'id, value, onchange, <option>', group: 'standard' },
  { tag: '<listbox>', aliases: '<list>', win32: 'LISTBOX', attrs: 'id, onchange, <option>', group: 'standard' },
  { tag: '<scrollbar>', aliases: '<scroll>', win32: 'SCROLLBAR (0–100)', attrs: 'id, value, onchange', group: 'standard' },
  { tag: '<progress>', aliases: '<bar>', win32: 'msctls_progress32', attrs: 'id, value, x, y, w, h', group: 'comctl6' },
  { tag: '<slider>', aliases: '<range>', win32: 'msctls_trackbar32', attrs: 'id, value, onchange, tip', group: 'comctl6' },
  { tag: '<statusbar>', aliases: '<status>', win32: 'msctls_statusbar32', attrs: 'id, text (auto-docks bottom)', group: 'comctl6' },
  { tag: '<tabs>', aliases: '<tab>', win32: 'SysTabControl32', attrs: 'id, onchange, <option>', group: 'comctl6' },
  { tag: '<spinner>', aliases: '<spin>', win32: 'msctls_updown32', attrs: 'id, value (auto-buddies input)', group: 'comctl6' },
  { tag: '<datepicker>', aliases: '<date>', win32: 'SysDateTimePick32', attrs: 'id, onchange', group: 'comctl6' },
  { tag: '<calendar>', aliases: '<cal>', win32: 'SysMonthCal32', attrs: 'id, onchange', group: 'comctl6' },
  { tag: '<tree>', aliases: '<treeview>', win32: 'SysTreeView32', attrs: 'id, onchange, <option>', group: 'comctl6' },
  { tag: '<table>', aliases: '<listview>, <grid>', win32: 'SysListView32', attrs: 'id, onchange, <option>', group: 'comctl6' },
  { tag: '<a>', aliases: '<link>', win32: 'SysLink', attrs: 'id, onclick, inner text', group: 'comctl6' },
  { tag: '<ip>', aliases: '<ipinput>', win32: 'SysIPAddress32', attrs: 'id, value="127.0.0.1"', group: 'comctl6' },
  { tag: '<hotkey>', aliases: '<shortcut>', win32: 'msctls_hotkey32', attrs: 'id, value', group: 'comctl6' },
];

export const DIAGNOSTICS: DiagItem[] = [
  { code: 'E0101', kind: 'error', category: 'Lexer', summary: 'Unexpected character in JavaScript source.' },
  { code: 'E0102', kind: 'error', category: 'Lexer', summary: 'Unterminated string literal (points to opening quote).' },
  { code: 'E0103', kind: 'error', category: 'Lexer', summary: 'Unterminated /* ... */ block comment.' },
  { code: 'E0201', kind: 'error', category: 'HTML', summary: 'Unknown HTML tag inside <window> (with Levenshtein suggestion).' },
  { code: 'E0202', kind: 'error', category: 'HTML', summary: 'Unknown HTML attribute (with Levenshtein suggestion).' },
  { code: 'E0203', kind: 'error', category: 'HTML', summary: 'Invalid non-integer coordinate, size, or numeric attribute value.' },
  { code: 'E0204', kind: 'error', category: 'HTML', summary: 'Duplicate control id (cites original declaration line).' },
  { code: 'E0205', kind: 'error', category: 'HTML', summary: 'Unclosed <window> or <script> tag (cites opening line).' },
  { code: 'E0206', kind: 'error', category: 'HTML', summary: 'Unsupported <input type="..."> value.' },
  { code: 'E0301', kind: 'error', category: 'JS / DOM', summary: 'Undefined variable or HTML control id (suggests closest match).' },
  { code: 'E0302', kind: 'error', category: 'JS / DOM', summary: 'Reassignment to a const binding (cites const declaration).' },
  { code: 'E0303', kind: 'error', category: 'JS / DOM', summary: 'Call to undefined function (suggests closest user or built-in name).' },
  { code: 'E0304', kind: 'error', category: 'JS / DOM', summary: 'Argument count mismatch against function definition.' },
  { code: 'E0305', kind: 'error', category: 'JS / DOM', summary: 'Unknown DOM property or method (with Levenshtein suggestion).' },
  { code: 'E0306', kind: 'error', category: 'JS / DOM', summary: 'Container method (.add()) called on a non-container control.' },
  { code: 'E0307', kind: 'error', category: 'JS / DOM', summary: 'return statement used outside a function.' },
  { code: 'E0308', kind: 'error', category: 'JS / DOM', summary: 'Parser syntax error with exact byte-offset span.' },
  { code: 'E0309', kind: 'error', category: 'Type & Null', summary: 'Division or modulo by literal 0 caught at compile time.' },
  { code: 'E0310', kind: 'error', category: 'Type & Null', summary: 'String operand used with numeric -, *, /, or %.' },
  { code: 'E0311', kind: 'error', category: 'JS / DOM', summary: 'Duplicate function definition (cites original line).' },
  { code: 'E0312', kind: 'error', category: 'Type & Null', summary: 'Type mismatch in declaration or assignment.' },
  { code: 'E0313', kind: 'error', category: 'Type & Null', summary: 'Argument type mismatch against typed parameter.' },
  { code: 'E0314', kind: 'error', category: 'Type & Null', summary: 'Return value type mismatch against declared return type.' },
  { code: 'E0315', kind: 'error', category: 'Type & Null', summary: 'Assigning null to a non-nullable variable, parameter, or return.' },
  { code: 'E0316', kind: 'error', category: 'Type & Null', summary: 'Unsafe use of nullable (T?) value without ?? or null check.' },
  { code: 'E0401', kind: 'error', category: 'Modules & Resources', summary: 'Imported module file not found.' },
  { code: 'E0402', kind: 'error', category: 'Modules & Resources', summary: 'Custom .ico icon file missing or invalid ICO header.' },
  { code: 'W0101', kind: 'warning', category: 'Lint / Safety', summary: 'Control rectangle extends outside <window> or uses negative coords.' },
  { code: 'W0102', kind: 'warning', category: 'Lint / Safety', summary: 'Control has zero or negative width or height.' },
  { code: 'W0103', kind: 'warning', category: 'Lint / Safety', summary: 'Unused variable declared but never read.' },
  { code: 'W0104', kind: 'warning', category: 'Lint / Safety', summary: 'Unused function defined but never called.' },
  { code: 'W0106', kind: 'warning', category: 'Lint / Safety', summary: '<button> has no onclick handler.' },
  { code: 'W0107', kind: 'warning', category: 'Lint / Safety', summary: 'Unreachable statement after return inside a block.' },
  { code: 'W0108', kind: 'warning', category: 'Lint / Safety', summary: 'JavaScript variable shadows an HTML control id.' },
  { code: 'W0109', kind: 'warning', category: 'Lint / Safety', summary: 'Multiple <window> root elements declared in one file.' },
  { code: 'W0110', kind: 'warning', category: 'Lint / Safety', summary: 'Static uac="admin" violates Principle of Least Privilege.' },
];

export const RESEARCH_REFS: ResearchRef[] = [
  { id: 1, authors: 'Barik, Ford, Murphy-Hill, Parnin', year: '2018', title: 'How Should Compilers Explain Problems to Developers?', venue: 'ESEC/FSE 2018', usage: 'Toulmin diagnostic layout (Claim, Evidence, Warrant, Help).' },
  { id: 2, authors: 'Barik, Smith, Lubick et al.', year: '2017', title: 'Do Developers Read Compiler Error Messages?', venue: 'ICSE 2017', usage: 'Visual hierarchy, color restraint, short context windows.' },
  { id: 3, authors: 'Becker, Denny, Pettit et al.', year: '2019', title: 'Compiler Error Messages Considered Unhelpful', venue: 'ITiCSE-WGR 2019', usage: 'Plain-language phrasing instead of parser internals.' },
  { id: 4, authors: 'Traver, V. J.', year: '2010', title: 'On Compiler Error Messages: What They Say and What They Mean', venue: 'Adv. HCI (10.1155/2010/602570)', usage: 'Cross-referencing original const, id, and function lines.' },
  { id: 5, authors: 'Marceau, Fisler, Krishnamurthi', year: '2011', title: 'Measuring the Effectiveness of Error Messages Designed for Novice Programmers', venue: 'SIGCSE 2011', usage: 'Exact byte-offset caret spans aligned to user code.' },
  { id: 6, authors: 'Levenshtein, V. I.', year: '1966', title: 'Binary Codes Capable of Correcting Deletions, Insertions, and Reversals', venue: 'Soviet Physics Doklady 10(8)', usage: 'x86-64 Wagner-Fischer edit-distance typo recovery.' },
  { id: 7, authors: 'Saltzer, J. H. & Schroeder, M. D.', year: '1975', title: 'The Protection of Information in Computer Systems', venue: 'Proc. IEEE 63(9)', usage: 'Default asInvoker UAC manifest and W0110 warning.' },
  { id: 8, authors: 'Motiee, Hawkey, Beznosov', year: '2010', title: 'Do Windows Users Follow the Principle of Least Privilege?', venue: 'SOUPS 2010', usage: 'Explicit <button shield> elevation cues (BCM_SETSHIELD).' },
  { id: 9, authors: 'Candea et al. / Stevens & Rago', year: '2004', title: 'Microreboot (OSDI 2004) & APUE Daemonization', venue: 'OSDI 2004', usage: 'Single-instance mutex, <=50ms SCM stop poll, atomic logs.' },
];

export const FAQ_ITEMS: FaqItem[] = [
  {
    q: 'What is Waml?',
    a: 'Waml is a compiled programming language created by Nader Mahbub Khan. It compiles HTML and JavaScript/TypeScript-like .waml files directly into standalone native Windows x86-64 PE64 executables using a 125,952-byte compiler written in FASM x86-64 assembly.',
  },
  {
    q: 'Does Waml bundle Electron, WebView2, or a browser engine?',
    a: 'No. Waml emits x86-64 machine code that calls Windows Win32 and Common Controls v6 APIs directly. Typical GUI and CLI executables are 28,160 to 38,912 bytes with zero runtime DLLs.',
  },
  {
    q: 'Are coordinates required in Waml HTML?',
    a: 'No. x, y, w/width, h/height, and window height are optional. Use <row>, <col>, <div>, <section>, <form>, or <br /> for automatic layout, or pass explicit 96-DPI pixel coordinates anywhere.',
  },
  {
    q: 'Are Waml windows resizable by default?',
    a: 'No. Windows default to non-resizable for predictable layouts. Add resizable="true" to <window> to enable resizing and maximize controls.',
  },
  {
    q: 'How does Waml handle Unicode and High-DPI monitors?',
    a: 'Every compiled binary uses UTF-16LE (*W) Win32 GUI APIs, UTF-8 console output (CP65001), HeapAlloc-backed dynamic strings with no 4 KB cap, a Per-Monitor DPI v2 manifest, and live WM_DPICHANGED rescaling.',
  },
  {
    q: 'How do daemons, SCM services, and UAC elevation work?',
    a: 'Use <daemon> for headless background processes (single-instance mutex, system tray, atomic FILE_APPEND_DATA logs) and <service> for Windows SCM services with automatic standalone fallback. Apps default to asInvoker UAC, warn W0110 on static uac="admin", and elevate on demand via uac.elevate() or uac.runAs().',
  },
];

export const CODE_HELLO = `<window title="Hello waml" width=380 height=150>
  <label id="info" x=20 y=22 w=340 h=24>Welcome to waml — HTML & JS compiled to native Win32!</label>
  <button x=20 y=64 w=150 h=34 onclick="sayHi()">Say Hello</button>
  <button x=190 y=64 w=150 h=34 onclick="close()">Quit</button>
</window>

<script>
  function sayHi() {
    alert("Hello from native x86-64 Win32!", "waml");
    info.text = "Clicked! Common Controls v6 + DPI v2 active.";
  }
</script>`;

export const CODE_BUILD = `# Assemble waml.exe, compile all 15 examples (--Werror), and run 4 CLI test suites
powershell -ExecutionPolicy Bypass -File build.ps1

# Compile any .waml source into a native PE64 executable
.\\waml.exe examples\\showcase.waml -o build\\showcase.exe
.\\build\\showcase.exe`;

export const CODE_TYPES = `import "math_mod.waml" as math;

let total: int = math.square(12);
let nick: string? = null;
let display: string = nick ?? "Guest";

let nums: array = [10, 20, 30];
nums.push(40);

let scores: map = {};
scores.set("alice", 100);

let buf: ptr = mem.alloc(64);
mem.write64(buf, 0, total);
mem.free(buf);`;

export const CODE_FFI = `extern "kernel32.dll" function GetCurrentProcessId(): int;
extern "msvcrt.dll" function c_strlen(s: string): int as "strlen";

let pid: int = GetCurrentProcessId();
let len: int = c_strlen("waml C FFI");

let lib: ptr = ffi.open("msvcrt.dll");
let fnAbs: ptr = ffi.sym(lib, "abs");
let v: int = ffi.call(fnAbs, -9876);
ffi.close(lib);`;

export const CODE_DIAG = `error[E0301]: undefined variable or control 'statuz'
   --> app.waml:9:3
    |
  8 |   LIMIT = 200;
  9 |   statuz.text = "Oops";
    |   ^^^^^^ not found in this scope
 10 |   p.innerText = "Bad prop";
    |
    = note: declare variables with let/var/const, or give HTML elements an id="..." attribute.
    = help: did you mean 'status'?`;

export const CODE_DAEMON = `<daemon name="WamlHeartbeat"
        interval=1000
        ontick="onTick()"
        tray="Waml Heartbeat Daemon"
        icon="waml.ico"
        uac="asInvoker">
</daemon>

<script>
  let isUnique: bool = daemon.singleInstance("Local\\\\WamlHeartbeatMutex");
  let ticks: int = 0;

  function onTick() {
    ticks = ticks + 1;
    daemon.log("_waml_daemon.log", "tick=" + ticks);
  }
</script>`;
