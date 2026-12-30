import type { DocPageMeta, FaqItem, GalleryTab, PageId, SectionId, SpecItem } from '../types';

export const SECTIONS: { id: SectionId; label: string; defaultPage: PageId }[] = [
  { id: 'essentials', label: 'Essentials', defaultPage: 'overview' },
  { id: 'guides', label: 'Guides', defaultPage: 'guide-ui' },
  { id: 'reference', label: 'Reference', defaultPage: 'ref-controls' },
  { id: 'resources', label: 'Resources', defaultPage: 'troubleshooting' },
];

export const DOC_PAGES: DocPageMeta[] = [
  {
    id: 'overview',
    route: '/overview',
    section: 'essentials',
    sectionLabel: 'Essentials',
    title: 'Waml v3.0 Documentation',
    shortTitle: 'Overview',
    summary:
      'Build native 25–47 KB Windows x86-64 desktop apps, daemons, and SCM services with HTML-inspired markup and statically typed JS/TS-style scripts.',
    audience: 'All developers',
    headings: [
      { id: 'why-waml', title: 'Why Waml: C Win32 vs Waml', level: 2 },
      { id: 'explore-paths', title: 'Explore by task', level: 2 },
      { id: 'is-and-is-not', title: 'What Waml is and is not', level: 2 },
      { id: 'specs', title: 'Verified v3.0 specifications', level: 2 },
    ],
    keywords: ['waml', 'overview', 'win32', 'pe64', 'fasm', 'native', 'windows', 'quickstart', 'size'],
  },
  {
    id: 'get-started',
    route: '/get-started',
    section: 'essentials',
    sectionLabel: 'Essentials',
    title: 'Get started with Waml',
    shortTitle: 'Get started',
    summary:
      'Assemble waml.exe with FASM, compile your first native Win32 window, switch to coordinate-free auto-layout, and build an interactive reactive app.',
    audience: 'Getting started',
    headings: [
      { id: 'prerequisites', title: 'Prerequisites and installation', level: 2 },
      { id: 'first-app', title: '1. Build your first native window', level: 2 },
      { id: 'auto-layout', title: '2. Layout without pixel math', level: 2 },
      { id: 'interactive-todo', title: '3. Build an interactive To-Do app', level: 2 },
      { id: 'next-steps', title: 'Next steps', level: 2 },
    ],
    keywords: ['install', 'fasm', 'build.ps1', 'hello', 'tutorial', 'autolayout', 'todo', 'first app'],
  },
  {
    id: 'architecture',
    route: '/architecture',
    section: 'essentials',
    sectionLabel: 'Essentials',
    title: 'Compiler architecture and PE64 format',
    shortTitle: 'Architecture & PE64',
    summary:
      'Understand how the 242 KB FASM x86-64 compiler translates .waml files into hardened 5-section PE32+ executables in a single pass.',
    audience: 'Systems & compiler',
    headings: [
      { id: 'pipeline', title: 'Four-phase single-pass pipeline', level: 2 },
      { id: 'what-you-ship', title: 'No runtime layers: straight to Win32', level: 2 },
      { id: 'optimizations', title: 'Inline optimizations and Debray compaction', level: 2 },
      { id: 'pe64-layout', title: 'Emitted PE32+ sections and security flags', level: 2 },
      { id: 'iat-imports', title: '155 Win32 APIs and dynamic DLL loading', level: 2 },
      { id: 'source-map', title: 'Compiler source file map', level: 2 },
    ],
    keywords: ['compiler', 'pipeline', 'pe64', 'aslr', 'dep', 'checksum', 'peephole', 'folding', 'debray', 'iat'],
  },
  {
    id: 'guide-ui',
    route: '/guides/ui',
    section: 'guides',
    sectionLabel: 'Guides',
    title: 'Build native Win32 UIs, dialogs, and graphics',
    shortTitle: 'Win32 UI & Graphics',
    summary:
      'Use 26 native Win32 and Common Controls v6 widgets, lifecycle hooks, responsive anchoring, modal dialogs, reactive state bindings, Windows 11 Dark Mode, and embedded assets.',
    audience: 'App builders',
    headings: [
      { id: 'lifecycle-hooks', title: 'Window lifecycle hooks and events', level: 2 },
      { id: 'visual-gallery', title: 'Visual component gallery', level: 2 },
      { id: 'forms-and-nav', title: 'Form attributes and keyboard Tab navigation', level: 2 },
      { id: 'layout-anchoring', title: 'Auto-layout and responsive anchor/flex resizing', level: 2 },
      { id: 'menus-accel', title: 'Menus, context menus, and native accelerators', level: 2 },
      { id: 'modal-dialogs', title: 'Modal <dialog> sub-windows', level: 2 },
      { id: 'reactive-state', title: 'Reactive state and {{...}} bindings', level: 2 },
      { id: 'dark-canvas-embed', title: 'Windows 11 Dark Mode, <canvas>, <img>, and embed:', level: 2 },
    ],
    keywords: [
      'window',
      'onload',
      'onclose',
      'onunload',
      'ondrop',
      'shortcut',
      'dialog',
      'state',
      'dark mode',
      'canvas',
      'embed',
      'anchor',
      'flex',
      'contextmenu',
    ],
  },
  {
    id: 'guide-language',
    route: '/guides/language',
    section: 'guides',
    sectionLabel: 'Guides',
    title: 'Language, static types, null safety, and defer',
    shortTitle: 'Language & Types',
    summary:
      'Write statically typed Waml scripts with non-null defaults, SSE2 binary64 floats, nominal structs, typed arrays, loop control, LIFO defer cleanup, and modules.',
    audience: 'App builders',
    headings: [
      { id: 'bindings', title: 'Variables, constants, and reactive state', level: 2 },
      { id: 'types-null', title: 'Static types and compile-time null safety', level: 2 },
      { id: 'floats-math', title: 'SSE2 binary64 floats and Math.*', level: 2 },
      { id: 'structs-arrays', title: 'Nominal structs and typed Task[] arrays', level: 2 },
      { id: 'control-flow', title: 'Loops: while, for, for..of, break, and continue', level: 2 },
      { id: 'defer', title: 'Scoped LIFO defer cleanups', level: 2 },
      { id: 'modules-collections', title: 'Modules, arrays, and FNV-1a maps', level: 2 },
    ],
    keywords: ['types', 'null', 'T?', '??', 'float', 'sse2', 'struct', 'defer', 'for..of', 'break', 'continue', 'import', 'map'],
  },
  {
    id: 'guide-runtime',
    route: '/guides/runtime',
    section: 'guides',
    sectionLabel: 'Guides',
    title: 'Memory management, threads, and crash reporting',
    shortTitle: 'Runtime & Concurrency',
    summary:
      'Understand Waml’s four-tier memory architecture, thread-local Hanson arenas, Perceus scope drops, worker thread UI marshaling, and ASLR-safe crash traces.',
    audience: 'Systems & compiler',
    headings: [
      { id: 'memory-tiers', title: 'Four-tier deterministic memory model', level: 2 },
      { id: 'tls-arenas', title: 'Hoard/TLS 64 KB Hanson arenas', level: 2 },
      { id: 'perceus-escape', title: 'Perceus local drops and Tofte-Talpin escape promotion', level: 2 },
      { id: 'hash-map', title: 'O(1) FNV-1a resizing hash map', level: 2 },
      { id: 'worker-threads', title: 'Background threads and WM_APP+1 UI marshaling', level: 2 },
      { id: 'crash-traces', title: 'ASLR-safe VEH PC-to-line crash reporting', level: 2 },
    ],
    keywords: ['memory', 'arena', 'tls', 'perceus', 'tofte', 'task.run', 'task.spawn', 'thread', 'wm_app', 'crash', 'veh', 'hashmap'],
  },
  {
    id: 'guide-system',
    route: '/guides/system',
    section: 'guides',
    sectionLabel: 'Guides',
    title: 'SQLite3, HTTP, JSON, OS APIs, C FFI, daemons, and UAC',
    shortTitle: 'Data, HTTP & System',
    summary:
      'Use tree-shaken native Windows subsystems inside a single executable: Room-style SQLite3, WinHTTP TLS, RFC 8259 JSON, OS APIs, 16 dialogs, C FFI, SCM services, and UAC.',
    audience: 'App builders',
    headings: [
      { id: 'one-exe', title: 'Single-executable system stack', level: 2 },
      { id: 'sqlite', title: 'Room-style embedded SQLite3 (db.*)', level: 2 },
      { id: 'http-json', title: 'WinHTTP TLS client and RFC 8259 JSON', level: 2 },
      { id: 'os-essentials', title: 'OS essentials: env, fs, clipboard, and process', level: 2 },
      { id: 'dialogs-ffi', title: '16 native Windows dialogs and C FFI', level: 2 },
      { id: 'daemons-uac', title: 'Headless daemons, SCM services, and least-privilege UAC', level: 2 },
    ],
    keywords: ['sqlite', 'db', 'http', 'https', 'winhttp', 'json', 'fs', 'env', 'clipboard', 'process', 'ffi', 'extern', 'daemon', 'service', 'uac', 'shield'],
  },
  {
    id: 'ref-controls',
    route: '/reference/controls',
    section: 'reference',
    sectionLabel: 'Reference',
    title: '26 Win32 controls and 17-bit attribute schema',
    shortTitle: 'Controls & Schema',
    summary:
      'Complete lookup table of all root tags and 26 native Win32/Common Controls v6 widgets, aliases, Win32 class names, script properties, and compile-time E0207 capabilities.',
    audience: 'All developers',
    headings: [
      { id: 'schema-overview', title: 'Compile-time 17-bit capability validation (E0207)', level: 2 },
      { id: 'controls-table', title: 'Filterable controls reference', level: 2 },
      { id: 'input-types', title: 'Supported <input type="..."> values', level: 2 },
    ],
    keywords: ['controls', 'widgets', 'E0207', 'E0306', 'button', 'input', 'listbox', 'table', 'tree', 'canvas', 'img', 'tabs', 'dialog'],
  },
  {
    id: 'ref-api',
    route: '/reference/api',
    section: 'reference',
    sectionLabel: 'Reference',
    title: 'Standard library API reference',
    shortTitle: 'Standard Library API',
    summary:
      'Exact signatures, parameter types, return values, and runtime notes for every built-in Waml namespace and dialog helper.',
    audience: 'All developers',
    headings: [
      { id: 'api-browser', title: 'Browse APIs by namespace', level: 2 },
      { id: 'ns-string', title: 'string methods', level: 3 },
      { id: 'ns-math', title: 'Math & Conversions', level: 3 },
      { id: 'ns-db', title: 'db.* (SQLite3)', level: 3 },
      { id: 'ns-json', title: 'json.*', level: 3 },
      { id: 'ns-http', title: 'http.*', level: 3 },
      { id: 'ns-os', title: 'env, fs, clipboard, process', level: 3 },
      { id: 'ns-task-arena', title: 'task.*, arena.*, mem.*', level: 3 },
      { id: 'ns-dialogs-ffi-sys', title: 'Dialogs, FFI, daemon.*, uac.*', level: 3 },
    ],
    keywords: ['api', 'signature', 'string', 'Math', 'json', 'http', 'db', 'env', 'fs', 'clipboard', 'process', 'task', 'arena', 'mem', 'ffi', 'daemon', 'uac', 'dialogs'],
  },
  {
    id: 'ref-cli',
    route: '/reference/cli',
    section: 'reference',
    sectionLabel: 'Reference',
    title: 'CLI flags, --check --json, VS Code, and code signing',
    shortTitle: 'CLI, IDE & Signing',
    summary:
      'Command-line reference for waml.exe, the structured JSON IDE protocol powering vscode-waml, build.ps1 verification suites, and Authenticode code signing.',
    audience: 'All developers',
    headings: [
      { id: 'cli-flags', title: 'waml.exe command-line options', level: 2 },
      { id: 'json-protocol', title: 'Structured JSON output (--check --json)', level: 2 },
      { id: 'vscode-ext', title: 'VS Code extension (vscode-waml)', level: 2 },
      { id: 'code-signing', title: 'Authenticode signing with signtool.exe', level: 2 },
    ],
    keywords: ['cli', 'flags', '--check', '--json', '--Werror', '--uac', '--icon', '--daemon', 'vscode', 'signtool', 'signing'],
  },
  {
    id: 'ref-diagnostics',
    route: '/reference/diagnostics',
    section: 'reference',
    sectionLabel: 'Reference',
    title: 'Diagnostics reference (31 errors, 9 warnings)',
    shortTitle: 'Diagnostics (40)',
    summary:
      'Searchable catalog of all 31 error codes (E0101–E0403) and 9 warning codes (W0101–W0110), Toulmin single-line formatting, and Levenshtein suggestion rules.',
    audience: 'All developers',
    headings: [
      { id: 'toulmin-format', title: 'Toulmin single-line output and Levenshtein scaling', level: 2 },
      { id: 'diag-catalog', title: 'Filterable diagnostic code table', level: 2 },
    ],
    keywords: ['diagnostics', 'errors', 'warnings', 'E0101', 'E0207', 'E0306', 'E0315', 'E0316', 'E0317', 'E0318', 'E0403', 'W0110', 'levenshtein'],
  },
  {
    id: 'troubleshooting',
    route: '/troubleshooting',
    section: 'resources',
    sectionLabel: 'Resources',
    title: 'Troubleshooting common compile and runtime issues',
    shortTitle: 'Troubleshooting',
    summary:
      'Symptom-led diagnostic procedures and verified fixes for schema mismatches, null safety errors, embedded asset paths, threading affinity, UAC warnings, and crash traces.',
    audience: 'All developers',
    headings: [
      { id: 'ts-e0207', title: 'error[E0207]: unsupported attribute', level: 2 },
      { id: 'ts-null', title: 'error[E0315] or error[E0316]: null safety rejection', level: 2 },
      { id: 'ts-embed', title: 'error[E0403]: embedded asset not found', level: 2 },
      { id: 'ts-threads', title: 'UI freeze or worker thread HWND rule', level: 2 },
      { id: 'ts-crash', title: 'Decoding waml crash: exception 0xC0000005', level: 2 },
      { id: 'ts-fasm', title: 'FASM.EXE not found when running build.ps1', level: 2 },
    ],
    keywords: ['troubleshooting', 'debug', 'crash', '0xC0000005', 'E0207', 'E0315', 'E0316', 'E0403', 'fasm', 'fix'],
  },
  {
    id: 'research',
    route: '/research',
    section: 'resources',
    sectionLabel: 'Resources',
    title: 'Research bibliography and engineering mapping',
    shortTitle: 'Research (29 Papers)',
    summary:
      'All 29 peer-reviewed papers and foundational systems texts mapped directly to the engineering problems they solved in Waml and the src/ files implementing them.',
    audience: 'Systems & compiler',
    headings: [
      { id: 'research-filter', title: 'Filter papers by engineering area', level: 2 },
    ],
    keywords: ['research', 'papers', 'bibliography', 'barik', 'mckeeman', 'debray', 'hanson', 'perceus', 'hoard', 'tofte', 'visser', 'elm'],
  },
  {
    id: 'faq',
    route: '/faq',
    section: 'resources',
    sectionLabel: 'Resources',
    title: 'FAQ, compatibility, and verification suite',
    shortTitle: 'FAQ & Compatibility',
    summary:
      'Direct answers on platform requirements, binary size, optional Windows DLL loading, and the automated tests run by build.ps1.',
    audience: 'All developers',
    headings: [
      { id: 'faq-list', title: 'Frequently asked questions', level: 2 },
      { id: 'compatibility', title: 'Platform and DLL compatibility', level: 2 },
      { id: 'verification', title: 'Automated verification suite (build.ps1)', level: 2 },
    ],
    keywords: ['faq', 'compatibility', 'windows', 'electron', 'webview', 'tests', 'verification', 'build.ps1'],
  },
];

export const LEGACY_HASH_MAP: Record<string, { pageId: PageId; anchor?: string }> = {
  overview: { pageId: 'overview' },
  'lesson-1': { pageId: 'get-started', anchor: 'first-app' },
  'lesson-2': { pageId: 'get-started', anchor: 'auto-layout' },
  'lesson-3': { pageId: 'get-started', anchor: 'interactive-todo' },
  gallery: { pageId: 'guide-ui', anchor: 'visual-gallery' },
  controls: { pageId: 'ref-controls' },
  script: { pageId: 'guide-language' },
  database: { pageId: 'guide-system', anchor: 'sqlite' },
  'ffi-dialogs': { pageId: 'guide-system', anchor: 'dialogs-ffi' },
  'daemons-uac': { pageId: 'guide-system', anchor: 'daemons-uac' },
  cli: { pageId: 'ref-cli' },
  diagnostics: { pageId: 'ref-diagnostics' },
  research: { pageId: 'research' },
  faq: { pageId: 'faq' },
};

export const SPECS: SpecItem[] = [
  { label: 'Compiler (waml.exe)', value: '242,176 B', note: 'Pure FASM x86-64, 5 passes, no linker' },
  { label: 'Emitted PE64 EXEs', value: '25–47 KB', note: '25,088–47,616 B across 35 examples (--Werror)' },
  { label: 'Native UI Stack', value: '26 Controls', note: 'Win32 + ComCtl v6, 17-bit E0207 schema' },
  { label: 'Core IAT Imports', value: '155 APIs', note: '8 core Windows DLLs; optional DLLs dynamic' },
  { label: 'Unicode & Buffers', value: 'UTF-16LE *W', note: 'CP65001 console + dynamic HeapAlloc >4095' },
  { label: 'PE64 Hardening', value: 'ASLR + NX', note: 'HIGH_ENTROPY_VA, .reloc, RFC 1071 CheckSum' },
  { label: 'Static Analysis', value: '31 E / 9 W', note: 'Toulmin layout, Levenshtein, --check --json' },
  { label: 'Research Basis', value: '29 Papers', note: 'Mapped directly to src/ modules' },
];

export const GALLERY_TABS: GalleryTab[] = [
  {
    id: 'inputs',
    label: 'Forms & Inputs',
    title: 'Labels, Inputs, Password, Placeholder, Disabled, Readonly & Select',
    summary:
      'Form tags lower directly to native EDIT, BUTTON, and COMBOBOX windows with WS_TABSTOP and IsDialogMessageW keyboard focus cycling.',
    image: './images/controls-inputs.svg',
    imageAlt:
      'Preview of Waml native Win32 form controls: input, password, spinner, dropdown select, checkbox, radio buttons, textarea, and SysLink',
    caption: 'Common Controls v6 form controls rendered natively on Windows.',
    codeLabel: 'forms.waml',
    code: `<window title="User Profile" width=420>
  <label>Display name:</label>
  <input id="nameIn" placeholder="Enter your name..." />

  <label>Password:</label>
  <password id="pwdIn" placeholder="Required" />

  <label>Role:</label>
  <select id="role" value=0 onchange="onRole()">
    <option>Developer</option>
    <option>Administrator</option>
  </select>

  <checkbox id="agree" checked>Accept license</checkbox>
  <textarea id="bio" readonly>Read-only preview text</textarea>
  <button id="saveBtn" onclick="save()">Save Profile</button>
</window>

<script>
  function onRole() { alert("Selected index: " + String(role.index)); }
  function save() {
    if (nameIn.value.trim() == "") {
      warn("Please enter a name.", "Validation");
      return;
    }
    alert("Saved: " + nameIn.value, "Profile");
  }
</script>`,
    tips: [
      'placeholder emits EM_SETCUEBANNER on <input> and <password>; applying it to <button> fails with E0207.',
      'disabled and readonly are validated per control kind at compile time.',
      'Tab, Shift+Tab, Enter, and Esc work out of the box via IsDialogMessageW.',
    ],
  },
  {
    id: 'ranges',
    label: 'Ranges & Pickers',
    title: 'Progress Bars, Trackbar Sliders, Date Picker, Calendar, IP & Hotkey',
    summary:
      'Common Controls v6 numeric, date, and input widgets bind directly to reactive state or script properties with zero third-party libraries.',
    image: './images/controls-ranges-pickers.svg',
    imageAlt:
      'Preview of Waml Common Controls v6 progress bar, trackbar slider, date picker, month calendar, IP address box, and hotkey control',
    caption: 'Native msctls_progress32, msctls_trackbar32, SysDateTimePick32, SysMonthCal32, and SysIPAddress32.',
    codeLabel: 'pickers.waml',
    code: `<window title="Controls" width=460>
  <label>Volume: {{vol}}%</label>
  <progress value={{vol}} />
  <slider id="volSlider" value=45 onchange="vol = volSlider.value;" />

  <label>Schedule date:</label>
  <datepicker id="due" />

  <label>Server IP:</label>
  <ip id="hostIp" value="127.0.0.1" />
</window>

<script>
  state vol: int = 45;
</script>`,
    tips: [
      'Reactive {{vol}} updates both the <label> caption and <progress value={{vol}} /> on every slider move.',
      'Unsupported attributes on <progress> (such as onclick) fail at compile time with E0207.',
    ],
  },
  {
    id: 'collections',
    label: 'Lists, Tabs & Trees',
    title: 'Listbox, Tabs, TreeView, and ListView Table with Double-Click Events',
    summary:
      'Collection widgets accept <option> children in markup and expose .add(), .remove(), .clear(), .index, and ondblclick in <script>.',
    image: './images/controls-collections.svg',
    imageAlt:
      'Preview of Waml collection widgets: listbox, tab control, hierarchical treeview, and listview table',
    caption: 'Native LISTBOX, SysTabControl32, SysTreeView32, and SysListView32.',
    codeLabel: 'collections.waml',
    code: `<window title="Explorer" width=500>
  <tabs id="nav" onchange="onTab()">
    <option>Files</option>
    <option>Logs</option>
  </tabs>
  <listbox id="items" ondblclick="openSelected()">
    <option>README.md</option>
    <option>build.ps1</option>
  </listbox>
</window>

<script>
  function onTab() { console.log("Active tab: " + String(nav.index)); }
  function openSelected() { alert("Opened index " + String(items.index)); }
</script>`,
    tips: [
      'Calling .add() on a non-collection widget such as <button> or <label> fails at compile time with E0306.',
      'ondblclick wires LBN_DBLCLK on <listbox> and NM_DBLCLK on <table> and <tree>.',
    ],
  },
  {
    id: 'unicode',
    label: 'Unicode & DPI v2',
    title: 'Full UTF-16LE (*W) Unicode and Live Per-Monitor DPI Awareness v2',
    summary:
      'Every GUI call uses wide UTF-16LE (*W) APIs with dynamic HeapAlloc spillover beyond 4,095 units, so Bangla, CJK, Arabic, and large documents never truncate.',
    image: './images/unicode-gui.svg',
    imageAlt:
      'Preview of Waml native Unicode GUI displaying Bangla, Japanese, Arabic, and English text crisply at high DPI',
    caption: 'examples/unicode_gui.waml — native UTF-16LE Win32 controls with live WM_DPICHANGED scaling.',
    codeLabel: 'examples/unicode_gui.waml (excerpt)',
    code: `<window title="Waml Unicode — বাংলা / 日本語" width=460>
  <label id="greet">স্বাগতম! こんにちは! مرحبا!</label>
  <textarea id="editor" anchor="fill">Large multi-byte UTF-8 text works cleanly past 10 KB.</textarea>
</window>`,
    tips: [
      'Static 4x8 KB ring buffers avoid heap churn for short strings while dynamically spilling to HeapAlloc above 4,095 UTF-16 units.',
      'Console executables automatically set CP_UTF8 (65001) at startup.',
    ],
  },
  {
    id: 'dark-gfx',
    label: 'Dark Mode & Canvas',
    title: 'Windows 11 Dark Mode, Double-Buffered <canvas>, and embed: Assets',
    summary:
      'Add theme="dark" for native DWM dark title bars and DarkMode_Explorer controls, draw flicker-free 2D graphics on <canvas>, and bundle PNG/JPG files inside .rsrc.',
    image: './images/one-exe.png',
    imageAlt:
      'Hand-drawn hub diagram showing app.exe (25-47 KB) bundling Dark Mode, SQLite3, HTTP + TLS, JSON, Daemons + UAC, and Threads with zero npm or DLLs',
    caption: 'Zero external asset files: embed:logo.png compiles straight into the PE64 .rsrc RT_RCDATA section.',
    codeLabel: 'dark-canvas.waml',
    code: `<window title="Dark Studio" width=440 height=280 theme="dark" onload="paint()">
  <img id="logo" src="embed:logo.png" x=16 y=16 w=48 h=48 />
  <canvas id="cv" x=80 y=16 w=340 h=180 />
  <button x=16 y=212 w=140 h=32 onclick="paint()">Redraw</button>
</window>

<script>
  function paint() {
    cv.clear(0x18181B);
    cv.fillRect(16, 16, 120, 64, 0x1D4ED8);
    cv.fillCircle(230, 88, 38, 0x0F766E);
    cv.drawText(20, 120, "Double-buffered Win32 GDI", 0xF8FAFC);
  }
</script>`,
    tips: [
      'Missing embed: files fail at compile time with E0403 (max 16 assets / 2 MB total).',
      'Graphics runtime (src/gfx_runtime.inc) is Debray tree-shaken: apps without theme="dark", <img>, or <canvas> emit 0 bytes of it.',
    ],
  },
];

export const FAQ_ITEMS: FaqItem[] = [
  {
    q: 'Can Waml compile an existing HTML, CSS, or React web app?',
    a: 'No. Waml is a compiled native Win32 programming language that borrows readable HTML-style tags and JS/TS-style syntax. It has no browser engine, CSS layout engine, DOM tree, or Node.js runtime.',
  },
  {
    q: 'Does Waml bundle Electron, WebView2, or external runtime DLLs?',
    a: 'No. Waml emits standalone Windows x86-64 PE64 binaries (25,088–47,616 bytes across 35 built-in examples) that call native Windows system DLLs directly.',
  },
  {
    q: 'What tools do I need to build Waml and compile .waml apps?',
    a: 'You only need FASM (Flat Assembler for Windows) to assemble waml.exe from src/. Once you have waml.exe, compiling any .waml source file into a native .exe requires zero external compilers, linkers, or SDKs.',
  },
  {
    q: 'Which Windows DLLs are required at runtime?',
    a: 'Core binaries import 155 APIs from 8 standard Windows system DLLs (kernel32, user32, gdi32, comctl32, shell32, comdlg32, ole32, advapi32). Optional subsystems (winsqlite3.dll, winhttp.dll, gdiplus.dll, dwmapi.dll, uxtheme.dll) are loaded dynamically via LoadLibraryA only when used.',
  },
  {
    q: 'Why does a minimal GUI app stay ~25 KB even with SQLite3, HTTP, JSON, and 2D graphics in the language?',
    a: 'Waml implements Debray-style per-binary runtime tree-shaking (rt_used[RT_MAX] in src/runtime.inc). Optional runtimes are omitted completely unless the program calls them.',
  },
  {
    q: 'Is Waml safe for long-running background daemons?',
    a: 'Yes. Reassigned string variables and replaced map entries free previous heap copies, Perceus scope-exit drops clean up non-escaping local strings on function return, and daemon loops reset their thread-local 64 KB Hanson arena automatically between ticks.',
  },
  {
    q: 'Does Waml require PDB files to report crash locations?',
    a: 'No. Every emitted binary embeds a compact 8-byte-per-entry (text_off, line) table in .rdata and registers an ASLR-safe Vectored Exception Handler that prints the exact faulting .waml filename and line number on fatal exceptions.',
  },
];
