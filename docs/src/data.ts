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
  scriptApi: string;
  attrs: string;
  group: 'root' | 'standard' | 'comctl6';
}

export interface GalleryTab {
  id: 'inputs' | 'ranges' | 'collections' | 'unicode';
  label: string;
  title: string;
  summary: string;
  image: string;
  imageAlt: string;
  caption: string;
  codeLabel: string;
  code: string;
  tips: string[];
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
  { id: 'overview', label: 'What Is Waml?', group: 'Start Here' },
  { id: 'lesson-1', label: '1. First Window', group: 'Start Here' },
  { id: 'lesson-2', label: '2. Auto-Layout', group: 'Start Here' },
  { id: 'lesson-3', label: '3. Build a To-Do App', group: 'Start Here' },
  { id: 'gallery', label: 'Visual Component Guide', group: 'Components' },
  { id: 'controls', label: 'All 24 Controls Reference', group: 'Components' },
  { id: 'script', label: 'Types, Null Safety & Modules', group: 'Scripting' },
  { id: 'database', label: 'Room Database (SQLite3)', group: 'Windows APIs' },
  { id: 'ffi-dialogs', label: 'Dialogs & C FFI', group: 'Windows APIs' },
  { id: 'daemons-uac', label: 'Daemons, Services & UAC', group: 'Windows APIs' },
  { id: 'cli', label: 'CLI Flags & Signing', group: 'Compiler' },
  { id: 'diagnostics', label: 'Diagnostics (36)', group: 'Compiler' },
  { id: 'research', label: 'Research Papers', group: 'Reference' },
  { id: 'faq', label: 'FAQ', group: 'Reference' },
];

export const SPECS: SpecItem[] = [
  { label: 'Compiler', value: '125,952 B', note: 'Pure FASM x86-64, no linker' },
  { label: 'Output EXE', value: '28–39 KB', note: 'Across 15 built-in examples' },
  { label: 'UI Engine', value: 'Win32 + CC6', note: '24 native OS controls, no WebView' },
  { label: 'Unicode', value: 'UTF-16LE *W', note: 'Bangla, CJK, Arabic & CP65001' },
  { label: 'DPI Scaling', value: 'PerMonitorV2', note: 'Live WM_DPICHANGED rescaling' },
  { label: 'Hardening', value: 'ASLR + NX', note: 'PE32+ CheckSum + VEH crash UI' },
  { label: 'Static Checks', value: '27E / 9W', note: 'Toulmin errors + Levenshtein' },
  { label: 'Author', value: 'Nader M. Khan', note: 'Waml v3.0' },
];

export const GALLERY_TABS: GalleryTab[] = [
  {
    id: 'inputs',
    label: 'Text & Forms',
    title: 'Labels, Inputs, Password, Spinner, Dropdown, Checkboxes & Textarea',
    summary:
      'Every form tag maps directly to a real Win32 control (EDIT, BUTTON, COMBOBOX, msctls_updown32, SysLink). Give any control an id="..." to read or update it directly in <script>.',
    image: './images/controls-inputs.svg',
    imageAlt:
      'Preview of Waml native Win32 form controls: input, password, spinner, dropdown select, checkbox, radio buttons, textarea, and SysLink',
    caption: 'Native Windows Common Controls v6 rendering for Waml form tags (examples/showcase.waml).',
    codeLabel: 'forms-example.waml',
    code: `<window title="User Profile" width=420>
  <label>Name:</label>
  <input id="nameIn" value="Nader" />

  <label>Password:</label>
  <password id="pwdIn" value="secret" />

  <label>Role:</label>
  <select id="role" value=0 onchange="onRole()">
    <option>Developer</option>
    <option>Administrator</option>
  </select>

  <checkbox id="agree" checked>Accept license</checkbox>
  <textarea id="bio">Multiline Win32 text area...</textarea>
  <button onclick="save()">Save Profile</button>
</window>

<script>
  function onRole() { alert("Selected index: " + role.index); }
  function save() {
    if (agree.checked) {
      alert("Saved " + nameIn.value + " (" + bio.value.length + " chars)");
    }
  }
</script>`,
    tips: [
      'Use .value for <input>, <password>, and <textarea>; use .text for <label> and <statusbar>.',
      'Use .checked (returns bool) for <checkbox> and <radio>.',
      'Add <spinner id="sp" value=42 /> immediately after an <input> to auto-buddy it.',
    ],
  },
  {
    id: 'ranges',
    label: 'Progress, Sliders & Pickers',
    title: 'Progress Bars, Sliders, Scrollbars, IPv4, Hotkeys & Calendar',
    summary:
      'Use built-in Common Controls v6 widgets for ranges, dates, IPv4 addresses, and keyboard shortcuts without writing Win32 boilerplate.',
    image: './images/controls-ranges-pickers.svg',
    imageAlt:
      'Preview of Waml progress bar, trackbar slider, scrollbar, IPv4 input, hotkey control, date picker, and month calendar',
    caption: 'msctls_progress32, msctls_trackbar32, SysIPAddress32, msctls_hotkey32, and SysMonthCal32.',
    codeLabel: 'ranges-pickers.waml',
    code: `<window title="System Controls" width=440>
  <label id="valLbl">Volume: 65%</label>
  <progress id="bar" value=65 />
  <slider id="vol" value=65 onchange="sync()" tip="Drag to change progress" />

  <label>Server IPv4:</label>
  <ip id="hostIp" value="127.0.0.1" />

  <label>Schedule Date:</label>
  <datepicker id="dt" onchange="onDate()" />
</window>

<script>
  function sync() {
    bar.value = vol.value;
    valLbl.text = "Volume: " + vol.value + "%";
  }
  function onDate() {
    valLbl.text = "Picked: " + dt.value + " | Host: " + hostIp.value;
  }
</script>`,
    tips: [
      '<progress>, <slider>, and <scrollbar> all use a 0–100 integer range via .value.',
      'Add tip="..." on any control to attach a native Win32 tooltip.',
      '<ip> exposes dotted IPv4 strings through .value (e.g. "127.0.0.1").',
    ],
  },
  {
    id: 'collections',
    label: 'Menus, Tabs, Lists & Tables',
    title: 'Menu Bars, Tabs, ListBoxes, TreeViews, ListViews & Status Bars',
    summary:
      'Populate <select>, <listbox>, <tabs>, <tree>, and <table> declaratively with <option> children, or mutate them dynamically using .add(), .remove(), and .clear().',
    image: './images/controls-collections.svg',
    imageAlt:
      'Preview of Waml menu bar, tabs, listbox, treeview, listview table, and bottom-docked statusbar',
    caption: 'Menu bar, SysTabControl32, LISTBOX, SysTreeView32, SysListView32, and auto-docked statusbar.',
    codeLabel: 'collections-menus.waml',
    code: `<window title="Workspace" width=520 height=340 resizable="true">
  <menu title="&File">
    <item title="&Open..." onclick="doOpen()" />
    <hr />
    <item title="E&xit" onclick="close()" />
  </menu>

  <tabs id="tabs" x=12 y=12 w=240 h=250 onchange="sb.text = 'Tab #' + tabs.index">
    <option>General</option>
    <option>Advanced</option>
  </tabs>

  <listbox id="items" x=264 y=12 w=240 h=250 onchange="sb.text = 'Item #' + items.index">
    <option>Alpha</option>
    <option>Beta</option>
  </listbox>

  <statusbar id="sb" text="Ready." />
</window>

<script>
  function doOpen() {
    let path: string = openFile();
    if (path.length > 0) {
      items.add(path);
      sb.text = "Added " + path;
    }
  }
</script>`,
    tips: [
      'Prefix a letter with & in menu titles (e.g. &File) for standard Windows Alt-key shortcuts.',
      'Read the selected index with .index (-1 when nothing is selected).',
      '<statusbar> docks to the bottom edge automatically and follows window resizes.',
    ],
  },
  {
    id: 'unicode',
    label: 'Unicode (*W) & Modules',
    title: 'Native UTF-16LE Unicode GUI + Namespaced Module Imports',
    summary:
      'Waml v3.0 emits UTF-16LE (*W) Win32 calls everywhere — Bangla, Japanese, Arabic, accented scripts, and Unicode file paths work out of the box with zero configuration.',
    image: './images/unicode-gui.svg',
    imageAlt:
      'Waml v3.0 UTF-16LE Unicode GUI window rendering Bangla, Japanese, and French text natively in Win32',
    caption: 'examples/unicode_gui.waml — compiled to a 34,816-byte PE64 executable.',
    codeLabel: 'examples/unicode_gui.waml',
    code: `<window title="waml v3.0 — বাংলা & 日本語"
        icon="waml.ico"
        app="waml Unicode Demo"
        version="3.0.0.0">
  <div>
    <label id="lblTitle">হ্যালো waml — Native UTF-16LE Win32 GUI (日本語 / Café)</label>
    <hr />
    <input id="uniInput" value="বাংলা টেক্সট" />
    <row>
      <button id="btnGo" onclick="onEcho()">Echo + Math</button>
      <button onclick="close()">Quit</button>
    </row>
    <label id="lblOut">Ready</label>
  </div>
  <statusbar id="sb">UTF-16LE *W Win32 + DPI v2 + ComCtl v6</statusbar>
</window>

<script>
import "math_mod.waml" as math;

function onEcho() {
    let txt: string = uniInput.value;
    lblOut.text = math.greet(txt) + " — sq(9)=" + math.square(9);
}
</script>`,
    tips: [
      'All GUI strings convert cleanly to UTF-16LE for CreateWindowExW, SetWindowTextW, and MessageBoxW.',
      'Dynamic strings use HeapAlloc — readFile() and string concatenation have no 4 KB cap.',
      'Use import "file.waml" as ns; to namespace functions with compile-time type & arity checks.',
    ],
  },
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
  { tag: '<window>', aliases: '—', win32: 'Top-level HWND', scriptApi: 'window.title, close()', attrs: 'title, width/w, height/h, resizable, uac, icon, app, ver, author, desc, onload', group: 'root' },
  { tag: '<daemon>', aliases: '—', win32: 'Headless daemon', scriptApi: 'daemon.*', attrs: 'name, interval/ms, ontick, tray, uac, icon, app, ver', group: 'root' },
  { tag: '<service>', aliases: '—', win32: 'Win32 SCM Service', scriptApi: 'daemon.*', attrs: 'name, interval/ms, ontick, uac, icon, app, ver', group: 'root' },
  { tag: '<label>', aliases: '<p>, <span>', win32: 'STATIC', scriptApi: '.text', attrs: 'id, text, x, y, w, h', group: 'standard' },
  { tag: '<button>', aliases: '<btn>', win32: 'BUTTON', scriptApi: '.text, .enable(), .disable()', attrs: 'id, text, shield (UAC), onclick, tip', group: 'standard' },
  { tag: '<input>', aliases: '—', win32: 'EDIT (single-line)', scriptApi: '.value, .focus()', attrs: 'id, value, type, tip', group: 'standard' },
  { tag: '<password>', aliases: '<input type="password">', win32: 'EDIT (ES_PASSWORD)', scriptApi: '.value', attrs: 'id, value, x, y, w, h', group: 'standard' },
  { tag: '<textarea>', aliases: '<memo>', win32: 'EDIT (multiline)', scriptApi: '.value', attrs: 'id, value, x, y, w, h', group: 'standard' },
  { tag: '<checkbox>', aliases: '<input type="checkbox">', win32: 'BUTTON (checkbox)', scriptApi: '.checked', attrs: 'id, checked, onchange', group: 'standard' },
  { tag: '<radio>', aliases: '<input type="radio">', win32: 'BUTTON (radio)', scriptApi: '.checked', attrs: 'id, checked, onclick', group: 'standard' },
  { tag: '<group>', aliases: '<fieldset>', win32: 'BUTTON (groupbox)', scriptApi: '.text', attrs: 'title, x, y, w, h', group: 'standard' },
  { tag: '<hr>', aliases: '<divider>', win32: 'STATIC (etched)', scriptApi: '—', attrs: 'x, y, w, h', group: 'standard' },
  { tag: '<select>', aliases: '<dropdown>', win32: 'COMBOBOX', scriptApi: '.index, .add(), .clear()', attrs: 'id, value, onchange, <option>', group: 'standard' },
  { tag: '<listbox>', aliases: '<list>', win32: 'LISTBOX', scriptApi: '.index, .add(), .remove(), .clear()', attrs: 'id, onchange, <option>', group: 'standard' },
  { tag: '<scrollbar>', aliases: '<scroll>', win32: 'SCROLLBAR (0–100)', scriptApi: '.value', attrs: 'id, value, onchange', group: 'standard' },
  { tag: '<progress>', aliases: '<bar>', win32: 'msctls_progress32', scriptApi: '.value (0–100)', attrs: 'id, value, x, y, w, h', group: 'comctl6' },
  { tag: '<slider>', aliases: '<range>', win32: 'msctls_trackbar32', scriptApi: '.value (0–100)', attrs: 'id, value, onchange, tip', group: 'comctl6' },
  { tag: '<statusbar>', aliases: '<status>', win32: 'msctls_statusbar32', scriptApi: '.text', attrs: 'id, text (auto-docks bottom)', group: 'comctl6' },
  { tag: '<tabs>', aliases: '<tab>', win32: 'SysTabControl32', scriptApi: '.index, .add()', attrs: 'id, onchange, <option>', group: 'comctl6' },
  { tag: '<spinner>', aliases: '<spin>', win32: 'msctls_updown32', scriptApi: '.value', attrs: 'id, value (auto-buddies input)', group: 'comctl6' },
  { tag: '<datepicker>', aliases: '<date>', win32: 'SysDateTimePick32', scriptApi: '.value', attrs: 'id, onchange', group: 'comctl6' },
  { tag: '<calendar>', aliases: '<cal>', win32: 'SysMonthCal32', scriptApi: '.value', attrs: 'id, onchange', group: 'comctl6' },
  { tag: '<tree>', aliases: '<treeview>', win32: 'SysTreeView32', scriptApi: '.add(), .clear()', attrs: 'id, onchange, <option>', group: 'comctl6' },
  { tag: '<table>', aliases: '<listview>, <grid>', win32: 'SysListView32', scriptApi: '.index, .add(), .clear()', attrs: 'id, onchange, <option>', group: 'comctl6' },
  { tag: '<a>', aliases: '<link>', win32: 'SysLink', scriptApi: 'onclick', attrs: 'id, onclick, inner text', group: 'comctl6' },
  { tag: '<ip>', aliases: '<ipinput>', win32: 'SysIPAddress32', scriptApi: '.value', attrs: 'id, value="127.0.0.1"', group: 'comctl6' },
  { tag: '<hotkey>', aliases: '<shortcut>', win32: 'msctls_hotkey32', scriptApi: '.value', attrs: 'id, value', group: 'comctl6' },
];

export const DIAGNOSTICS: DiagItem[] = [
  { code: 'E0101', kind: 'error', category: 'Lexer', summary: 'Unexpected character in script source.' },
  { code: 'E0102', kind: 'error', category: 'Lexer', summary: 'Unterminated string literal (points to opening quote).' },
  { code: 'E0103', kind: 'error', category: 'Lexer', summary: 'Unterminated /* ... */ block comment.' },
  { code: 'E0201', kind: 'error', category: 'HTML', summary: 'Unknown UI tag inside <window> (with Levenshtein suggestion).' },
  { code: 'E0202', kind: 'error', category: 'HTML', summary: 'Unknown tag attribute (with Levenshtein suggestion).' },
  { code: 'E0203', kind: 'error', category: 'HTML', summary: 'Invalid non-integer coordinate, size, or numeric attribute value.' },
  { code: 'E0204', kind: 'error', category: 'HTML', summary: 'Duplicate control id (cites original declaration line).' },
  { code: 'E0205', kind: 'error', category: 'HTML', summary: 'Unclosed <window> or <script> tag (cites opening line).' },
  { code: 'E0206', kind: 'error', category: 'HTML', summary: 'Unsupported <input type="..."> value.' },
  { code: 'E0301', kind: 'error', category: 'JS / DOM', summary: 'Undefined variable or control id (suggests closest match).' },
  { code: 'E0302', kind: 'error', category: 'JS / DOM', summary: 'Reassignment to a const binding (cites const declaration).' },
  { code: 'E0303', kind: 'error', category: 'JS / DOM', summary: 'Call to undefined function (suggests closest user or built-in name).' },
  { code: 'E0304', kind: 'error', category: 'JS / DOM', summary: 'Argument count mismatch against function definition.' },
  { code: 'E0305', kind: 'error', category: 'JS / DOM', summary: 'Unknown control property or method (with Levenshtein suggestion).' },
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
  { code: 'W0108', kind: 'warning', category: 'Lint / Safety', summary: 'Script variable shadows a control id.' },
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
    q: 'Can I compile an existing HTML/CSS/React web app with Waml?',
    a: 'No. Waml is its own native Win32 programming language that uses familiar HTML-like tags and JavaScript/TypeScript-style syntax to make Win32 programming easy to learn. It does not bundle a browser engine, CSS renderer, or Node.js runtime.',
  },
  {
    q: 'What is Waml best used for?',
    a: 'Small, fast, zero-dependency Windows desktop utilities, installers, admin/UAC tools, background tray daemons, Windows SCM services, and CLI tools where a 28–39 KB standalone .exe is better than shipping a 100+ MB Electron bundle.',
  },
  {
    q: 'Are coordinates required in Waml layouts?',
    a: 'No. x, y, w/width, h/height, and window height are optional. Use <row>, <col>, <div>, <section>, <form>, or <br /> to stack controls automatically, or pass explicit 96-DPI pixel coordinates anywhere.',
  },
  {
    q: 'Are Waml windows resizable by default?',
    a: 'No. Windows default to fixed size for clean dialog and utility layouts. Add resizable="true" to <window> whenever you want a resizable window.',
  },
  {
    q: 'How does Waml handle Unicode and High-DPI monitors?',
    a: 'Every compiled binary uses UTF-16LE (*W) Win32 GUI APIs, UTF-8 console output (CP65001), HeapAlloc-backed dynamic strings with no 4 KB limit, an embedded Per-Monitor DPI v2 manifest, and live WM_DPICHANGED rescaling.',
  },
  {
    q: 'How do daemons, SCM services, and UAC elevation work?',
    a: 'Use <daemon> for headless background processes (single-instance mutex, system tray, atomic FILE_APPEND_DATA logs) and <service> for native Windows SCM services with automatic standalone dev fallback. Apps default to asInvoker UAC, warn W0110 on static uac="admin", and elevate on demand via uac.elevate() or uac.runAs().',
  },
];

export const CODE_HELLO = `<window title="Hello waml" width=380 height=150>
  <label id="info" x=20 y=22 w=340 h=24>Welcome to waml — native Win32 GUI!</label>
  <button x=20 y=64 w=150 h=34 onclick="sayHi()">Say Hello</button>
  <button x=190 y=64 w=150 h=34 onclick="close()">Quit</button>
</window>

<script>
  function sayHi() {
    alert("Hello from native x86-64 Win32!", "waml");
    info.text = "Clicked! Common Controls v6 + DPI v2 active.";
  }
</script>`;

export const CODE_BUILD = `# 1. Build waml.exe (requires FASM) and verify all 15 examples + tests
powershell -ExecutionPolicy Bypass -File build.ps1

# 2. Compile your .waml file directly into a native Windows PE64 .exe
.\\waml.exe examples\\hello.waml -o build\\hello.exe
.\\build\\hello.exe`;

export const CODE_AUTOLAYOUT = `<window title="waml Auto-Layout" width=460 height=300>
  <label id="heading">Zero-Coordinate Auto-Layout Demo</label>
  <hr />

  <label>Enter your name:</label>
  <input id="nameBox" value="Nader" />

  <row>
    <button id="greetBtn" onclick="onGreet()">Greet</button>
    <button id="clearBtn" onclick="onClear()">Clear</button>
  </row>

  <label id="statusLbl">Ready — click Greet.</label>
  <progress id="bar" value=40 />
  <statusbar id="sb">Auto-Layout + DPI v2 + ComCtl v6</statusbar>
</window>

<script>
  import "math_mod.waml";
  let clicks: int = 0;

  function onGreet() {
    clicks++;
    let raw: string? = nameBox.value;
    let who: string = raw ?? "Guest";
    statusLbl.text = greet(who) + " (click #" + clicks + ", sq=" + square(clicks) + ")";
    bar.value = (clicks * 20) % 100;
    sb.text = "Clicks: " + clicks;
  }

  function onClear() {
    nameBox.value = "";
    statusLbl.text = "Cleared.";
    bar.value = 0;
  }
</script>`;

export const CODE_TODO = `<window title="waml Tasks" width=460 height=360>
  <label x=20 y=16 w=100 h=20>New task:</label>
  <input id="taskInput" value="" x=20 y=38 w=300 h=28 />
  <button x=330 y=38 w=110 h=28 onclick="addTask()">Add</button>

  <checkbox id="urgent" x=20 y=74 w=160 h=22>Mark as urgent</checkbox>
  <listbox id="tasks" x=20 y=104 w=420 h=175 onchange="onSelect()" />

  <button x=20 y=290 w=140 h=30 onclick="removeTask()">Remove Selected</button>
  <button x=170 y=290 w=110 h=30 onclick="clearTasks()">Clear All</button>

  <label id="info" x=20 y=330 w=280 h=20>Ready.</label>
  <label id="clock" x=310 y=330 w=130 h=20>Uptime: 0s</label>
  <timer ms=1000 ontick="onTick()" />
</window>

<script>
  let totalAdded = 0;
  let secs = 0;

  function addTask() {
    let text = taskInput.value;
    if (text.length > 0) {
      if (urgent.checked) { tasks.add("[URGENT] " + text); }
      else { tasks.add(text); }
      totalAdded++;
      taskInput.value = "";
      info.text = "Total added: " + totalAdded;
      taskInput.focus();
    } else { beep(); }
  }

  function onSelect() {
    if (tasks.index >= 0) { info.text = "Selected item #" + (tasks.index + 1); }
  }

  function removeTask() {
    if (tasks.index >= 0) { tasks.remove(tasks.index); }
  }

  function clearTasks() {
    if (confirm("Clear all tasks?", "Confirm")) { tasks.clear(); totalAdded = 0; }
  }

  function onTick() { secs++; clock.text = "Uptime: " + secs + "s"; }
</script>`;

export const CODE_TYPES = `import "math_mod.waml" as math;

// 1. Static types (optional annotations + compile-time inference)
let total: int = math.square(12);      // 144
let ok: bool = true;

// 2. Null safety: T? must be unwrapped with ?? before use
let nick: string? = null;
let display: string = nick ?? "Guest"; // safe non-null string

// 3. ProcessHeap-backed dynamic arrays & string-keyed maps
let nums: array = [10, 20, 30];
nums.push(40);                         // auto-grows 2x

let scores: map = {};
scores.set("alice", 100);

// 4. Tracked raw memory allocations
let buf: ptr = mem.alloc(64);
mem.write64(buf, 0, total);
mem.free(buf);`;

export const CODE_FFI = `// Declarative C FFI (type-checked at compile time, up to 8 args)
extern "kernel32.dll" function GetCurrentProcessId(): int;
extern "msvcrt.dll" function c_strlen(s: string): int as "strlen";

function runFfiAndDialogs() {
  let name: string = prompt("Enter your name:", "Nader", "waml Input");
  let choice: int = confirmCancel("Save changes for " + name + "?", "Confirm");
  if (choice == 1) {
    let path: string = saveFile();
    if (path.length > 0) {
      writeFile(path, "PID=" + GetCurrentProcessId() + " len=" + c_strlen(name));
    }
  }
}`;

export const CODE_DAEMON = `<!-- Least-privilege UAC Manager with native shield buttons -->
<window title="waml UAC & Service Manager" uac="asInvoker" onload="refreshStatus()">
  <label id="elevLbl">Checking token elevation...</label>
  <row>
    <button w=170 shield onclick="doElevate()">Restart as Admin</button>
    <button w=170 shield onclick="doInstall()">Install Service</button>
  </row>
  <button w=170 onclick="doNotify()">Tray Notification</button>
  <statusbar id="sb">UAC: asInvoker (default least privilege)</statusbar>
</window>

<script>
  function refreshStatus() {
    if (uac.isElevated()) { elevLbl.text = "Token: ELEVATED (Admin)"; }
    else { elevLbl.text = "Token: STANDARD USER (asInvoker)"; }
  }
  function doElevate() {
    if (!uac.isElevated() && uac.elevate()) { close(); }
  }
  function doInstall() {
    if (uac.isElevated()) { daemon.install("WamlDemoSvc", "Waml Demo Service"); }
    else { warn("Click 'Restart as Admin' first.", "Elevation Required"); }
  }
  function doNotify() {
    daemon.notify("waml UAC Manager", "Delivered from native Win32!");
  }
</script>`;

export const CODE_SIGN = `# Build with embedded icon and PE version info
.\\waml.exe app.waml -o release\\MyApp.exe --icon app.ico --app "MyApp" --ver 1.0.0.0 --author "Your Name"

# Sign with Windows SDK signtool.exe (SHA-256 + RFC 3161 timestamp)
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /f cert.pfx /p <password> release\\MyApp.exe
signtool verify /pa /v release\\MyApp.exe`;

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
