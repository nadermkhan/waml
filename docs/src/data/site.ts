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
    title: 'Waml Documentation',
    shortTitle: 'Overview',
    summary:
      'Write native Windows desktop apps, CLI tools, system-tray daemons, and services using HTML-like UI tags and TypeScript-style code — compiled into tiny standalone .exe files.',
    audience: 'All developers',
    headings: [
      { id: 'why-waml', title: 'Why developers use Waml', level: 2 },
      { id: 'quick-taste', title: 'Your first app in 20 lines', level: 2 },
      { id: 'explore-paths', title: 'Explore by task', level: 2 },
      { id: 'what-you-get', title: 'What comes in the box', level: 2 },
    ],
    keywords: ['waml', 'overview', 'download', 'install', 'windows', 'desktop', 'gui', 'quickstart'],
  },
  {
    id: 'get-started',
    route: '/get-started',
    section: 'essentials',
    sectionLabel: 'Essentials',
    title: 'Download and install Waml',
    shortTitle: 'Download & Install',
    summary:
      'Download waml.exe, add it to your Windows PATH, install the VS Code extension, and compile and run your first native Windows executable in under 3 minutes.',
    audience: 'Getting started',
    headings: [
      { id: 'install-waml', title: '1. Download waml.exe and add to PATH', level: 2 },
      { id: 'install-vscode', title: '2. Install the VS Code extension', level: 2 },
      { id: 'first-program', title: '3. Create and run hello.waml', level: 2 },
      { id: 'package-release', title: '4. Add an icon, version, and app metadata', level: 2 },
      { id: 'next-steps', title: 'Next steps', level: 2 },
    ],
    keywords: ['download', 'install', 'path', 'powershell', 'vscode', 'hello', 'icon', 'release', 'quickstart'],
  },
  {
    id: 'tutorials',
    route: '/tutorials',
    section: 'essentials',
    sectionLabel: 'Essentials',
    title: 'Step-by-step tutorials',
    shortTitle: 'Tutorials',
    summary:
      'Build three complete, runnable Windows applications from scratch: a reactive settings app with a modal dialog, a persistent SQLite task manager, and a Dark Mode API viewer.',
    audience: 'Getting started',
    headings: [
      { id: 'tut-reactive', title: 'Tutorial 1: Reactive UI with a modal dialog', level: 2 },
      { id: 'tut-sqlite', title: 'Tutorial 2: Persistent SQLite task manager', level: 2 },
      { id: 'tut-api', title: 'Tutorial 3: Dark Mode REST API viewer', level: 2 },
    ],
    keywords: ['tutorial', 'todo', 'sqlite', 'dialog', 'state', 'http', 'json', 'dark mode', 'walkthrough'],
  },
  {
    id: 'guide-ui',
    route: '/guides/ui',
    section: 'guides',
    sectionLabel: 'Guides',
    title: 'UI, layout, dialogs, Dark Mode, and graphics',
    shortTitle: 'UI, Layout & Graphics',
    summary:
      'Build responsive native Windows interfaces with 32 built-in HTML-aligned controls, coordinate-free layout, reactive state bindings, menus, keyboard shortcuts, modal dialogs, Dark Mode, canvas drawing, and embedded images.',
    audience: 'App builders',
    headings: [
      { id: 'lifecycle-hooks', title: 'Window events and lifecycle hooks', level: 2 },
      { id: 'visual-gallery', title: 'Interactive component gallery', level: 2 },
      { id: 'layout-anchoring', title: 'Coordinate-free layout and responsive resizing', level: 2 },
      { id: 'menus-accel', title: 'Menus, right-click menus, and keyboard shortcuts', level: 2 },
      { id: 'modal-dialogs', title: 'Custom modal <dialog> windows', level: 2 },
      { id: 'reactive-state', title: 'Reactive state and {{...}} bindings', level: 2 },
      { id: 'dark-canvas-embed', title: 'Windows 11 Dark Mode, <canvas>, <img>, and embed:', level: 2 },
    ],
    keywords: [
      'window',
      'onload',
      'onclose',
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
      'placeholder',
    ],
  },
  {
    id: 'guide-language',
    route: '/guides/language',
    section: 'guides',
    sectionLabel: 'Guides',
    title: 'Language, static types, structs, and defer',
    shortTitle: 'Language & Types',
    summary:
      'Write clean, type-safe application logic with non-null defaults, floating-point math, nominal structs, typed arrays, loop control, scoped defer cleanups, and reusable modules.',
    audience: 'App builders',
    headings: [
      { id: 'bindings', title: 'Variables, constants, and reactive state', level: 2 },
      { id: 'types-null', title: 'Static types and null safety (T? and ??)', level: 2 },
      { id: 'floats-math', title: 'Floating-point numbers and Math.*', level: 2 },
      { id: 'structs-arrays', title: 'Structs and typed arrays (Task[])', level: 2 },
      { id: 'control-flow', title: 'Conditionals, loops, for..of, break, and continue', level: 2 },
      { id: 'defer', title: 'Automatic cleanup with defer', level: 2 },
      { id: 'modules-collections', title: 'Importing modules, arrays, and maps', level: 2 },
    ],
    keywords: ['types', 'null', 'T?', '??', 'float', 'struct', 'defer', 'for..of', 'break', 'continue', 'import', 'map', 'array'],
  },
  {
    id: 'guide-concurrency',
    route: '/guides/concurrency',
    section: 'guides',
    sectionLabel: 'Guides',
    title: 'Background tasks, memory cleanup, and crash traces',
    shortTitle: 'Tasks & Memory',
    summary:
      'Keep desktop windows responsive with background workers, run parallel jobs with task.spawn, keep long-running daemons leak-free, and read automatic crash line reports.',
    audience: 'App builders',
    headings: [
      { id: 'ui-workers', title: 'Keep the UI responsive with task.run', level: 2 },
      { id: 'parallel-jobs', title: 'Run parallel jobs with task.spawn and join', level: 2 },
      { id: 'memory-tips', title: 'Managing memory in long-running apps and daemons', level: 2 },
      { id: 'crash-traces', title: 'Automatic .waml:line crash traces', level: 2 },
    ],
    keywords: ['task.run', 'task.spawn', 'task.join', 'task.joinStr', 'background', 'threads', 'arena.reset', 'mem.free', 'crash'],
  },
  {
    id: 'guide-system',
    route: '/guides/system',
    section: 'guides',
    sectionLabel: 'Guides',
    title: 'SQLite, HTTP, JSON, files, FFI, daemons, and UAC',
    shortTitle: 'Data, HTTP & System',
    summary:
      'Use Waml’s built-in standard library for local SQLite databases, HTTPS APIs, JSON, files, clipboard, child processes, native dialogs, C DLL calls, background daemons, and UAC elevation.',
    audience: 'App builders',
    headings: [
      { id: 'one-exe', title: 'One executable, zero external DLLs', level: 2 },
      { id: 'sqlite', title: 'Local SQLite databases (db.*)', level: 2 },
      { id: 'http-json', title: 'HTTPS requests and JSON (http.*, json.*)', level: 2 },
      { id: 'os-essentials', title: 'Files, environment, clipboard, and processes', level: 2 },
      { id: 'dialogs-ffi', title: 'Native Windows dialogs and calling C DLLs', level: 2 },
      { id: 'daemons-uac', title: 'System-tray daemons, Windows services, and UAC', level: 2 },
    ],
    keywords: ['sqlite', 'db', 'http', 'https', 'json', 'fs', 'env', 'clipboard', 'process', 'ffi', 'extern', 'daemon', 'service', 'uac', 'shield'],
  },
  {
    id: 'examples',
    route: '/examples',
    section: 'guides',
    sectionLabel: 'Guides',
    title: 'Extended examples cookbook',
    shortTitle: 'Examples Cookbook',
    summary:
      'Complete, full-file .waml applications you can copy, compile, and customize: Notepad, SQLite Notes, Dark Mode REST Client, 2D Canvas Dashboard, Tray Daemon, and UAC Admin Tool.',
    audience: 'All developers',
    headings: [
      { id: 'cookbook-browser', title: 'Browse full-file examples', level: 2 },
      { id: 'ex-notepad', title: 'Mini Notepad with shortcuts and drag-and-drop', level: 3 },
      { id: 'ex-sqlite-notes', title: 'SQLite Notes & Tasks manager', level: 3 },
      { id: 'ex-rest-client', title: 'Dark Mode REST API client', level: 3 },
      { id: 'ex-canvas-dash', title: '2D Canvas chart dashboard with embed: logo', level: 3 },
      { id: 'ex-tray-daemon', title: 'System-tray monitor daemon', level: 3 },
      { id: 'ex-uac-tool', title: 'Least-privilege UAC admin tool & C FFI', level: 3 },
    ],
    keywords: ['examples', 'cookbook', 'notepad', 'sqlite', 'rest', 'canvas', 'daemon', 'uac', 'sample', 'recipes'],
  },
  {
    id: 'ref-controls',
    route: '/reference/controls',
    section: 'reference',
    sectionLabel: 'Reference',
    title: 'UI controls reference (35 widgets)',
    shortTitle: 'UI Controls (35)',
    summary:
      'Complete reference for all root tags and 35 native Windows HTML-aligned UI widgets, aliases, allowed attributes, and script properties and methods.',
    audience: 'All developers',
    headings: [
      { id: 'schema-overview', title: 'Compile-time attribute validation', level: 2 },
      { id: 'component-catalog', title: 'Component catalog (35 controls)', level: 2 },
      { id: 'family-actions', title: 'Actions & Typography', level: 3 },
      { id: 'family-inputs', title: 'Form Inputs & Selection', level: 3 },
      { id: 'family-ranges', title: 'Ranges, Progress & Pickers', level: 3 },
      { id: 'family-collections', title: 'Collections, Trees & Tables', level: 3 },
      { id: 'family-containers', title: 'Containers, Layout & Dropzone', level: 3 },
      { id: 'family-graphics', title: 'Graphics, Media & Rich Text', level: 3 },
      { id: 'controls-table', title: 'Compact quick-reference matrix', level: 2 },
      { id: 'input-types', title: 'Supported <input type="..."> values', level: 2 },
    ],
    keywords: ['controls', 'widgets', 'button', 'input', 'listbox', 'table', 'tree', 'canvas', 'img', 'tabs', 'dialog', 'E0207'],
  },
  {
    id: 'ref-api',
    route: '/reference/api',
    section: 'reference',
    sectionLabel: 'Reference',
    title: 'Standard library API reference',
    shortTitle: 'Standard Library API',
    summary:
      'Function signatures, parameters, return values, and usage examples for every built-in Waml namespace and dialog helper.',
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
    title: 'CLI, VS Code extension, and code signing',
    shortTitle: 'CLI & Packaging',
    summary:
      'Command-line flags for waml.exe, setting app icons and Windows version info, installing vscode-waml, and signing release binaries with signtool.exe.',
    audience: 'All developers',
    headings: [
      { id: 'cli-flags', title: 'waml.exe command-line options', level: 2 },
      { id: 'vscode-ext', title: 'VS Code extension (vscode-waml)', level: 2 },
      { id: 'json-protocol', title: 'Editor integration (--check --json)', level: 2 },
      { id: 'code-signing', title: 'Signing release builds with signtool.exe', level: 2 },
    ],
    keywords: ['cli', 'flags', '--icon', '--app', '--ver', '--uac', '--daemon', '--check', '--Werror', 'vscode', 'signtool'],
  },
  {
    id: 'ref-diagnostics',
    route: '/reference/diagnostics',
    section: 'reference',
    sectionLabel: 'Reference',
    title: 'Errors and warnings reference (40 codes)',
    shortTitle: 'Errors & Warnings',
    summary:
      'Searchable guide to all 31 compile-time error codes (E0101–E0403) and 9 warning codes (W0101–W0110) with plain-language explanations and fixes.',
    audience: 'All developers',
    headings: [
      { id: 'diag-format', title: 'Reading Waml compiler messages', level: 2 },
      { id: 'diag-catalog', title: 'Filterable diagnostic code table', level: 2 },
    ],
    keywords: ['errors', 'warnings', 'diagnostics', 'E0207', 'E0306', 'E0315', 'E0316', 'E0317', 'E0318', 'E0403', 'W0110'],
  },
  {
    id: 'troubleshooting',
    route: '/troubleshooting',
    section: 'resources',
    sectionLabel: 'Resources',
    title: 'Troubleshooting',
    shortTitle: 'Troubleshooting',
    summary:
      'Fast fixes for the most common compile-time and runtime issues when building Windows apps with Waml.',
    audience: 'All developers',
    headings: [
      { id: 'ts-e0207', title: 'error[E0207]: unsupported attribute', level: 2 },
      { id: 'ts-null', title: 'error[E0315] or error[E0316]: null safety errors', level: 2 },
      { id: 'ts-embed', title: 'error[E0403]: embedded asset not found', level: 2 },
      { id: 'ts-threads', title: 'UI freezes during HTTP/file calls', level: 2 },
      { id: 'ts-crash', title: 'Reading waml crash: exception line reports', level: 2 },
      { id: 'ts-path', title: 'waml is not recognized in PowerShell', level: 2 },
    ],
    keywords: ['troubleshooting', 'debug', 'crash', 'E0207', 'E0315', 'E0316', 'E0403', 'path', 'fix'],
  },
  {
    id: 'faq',
    route: '/faq',
    section: 'resources',
    sectionLabel: 'Resources',
    title: 'FAQ and compatibility',
    shortTitle: 'FAQ & Compatibility',
    summary:
      'Answers to common developer questions on Windows support, executable size, built-in libraries, and contributing.',
    audience: 'All developers',
    headings: [
      { id: 'faq-list', title: 'Frequently asked questions', level: 2 },
      { id: 'compatibility', title: 'System requirements', level: 2 },
      { id: 'internals-link', title: 'Compiler internals and contributing', level: 2 },
    ],
    keywords: ['faq', 'compatibility', 'windows', 'electron', 'webview', 'sqlite', 'contributing'],
  },
];

export const LEGACY_HASH_MAP: Record<string, { pageId: PageId; anchor?: string }> = {
  overview: { pageId: 'overview' },
  architecture: { pageId: 'faq', anchor: 'internals-link' },
  'lesson-1': { pageId: 'get-started', anchor: 'first-program' },
  'lesson-2': { pageId: 'tutorials', anchor: 'tut-reactive' },
  'lesson-3': { pageId: 'tutorials', anchor: 'tut-sqlite' },
  gallery: { pageId: 'guide-ui', anchor: 'visual-gallery' },
  controls: { pageId: 'ref-controls' },
  script: { pageId: 'guide-language' },
  database: { pageId: 'guide-system', anchor: 'sqlite' },
  'ffi-dialogs': { pageId: 'guide-system', anchor: 'dialogs-ffi' },
  'daemons-uac': { pageId: 'guide-system', anchor: 'daemons-uac' },
  cli: { pageId: 'ref-cli' },
  diagnostics: { pageId: 'ref-diagnostics' },
  research: { pageId: 'faq', anchor: 'internals-link' },
  faq: { pageId: 'faq' },
};

export const SPECS: SpecItem[] = [
  { label: 'App Binary Size', value: '25–47 KB', note: 'Single standalone .exe, zero DLLs' },
  { label: 'UI Controls', value: '32 Widgets', note: 'HTML-aligned Win32, DPI v2 & Dark Mode' },
  { label: 'Built-In Stack', value: 'SQLite + TLS', note: 'JSON, files, clipboard, threads, UAC' },
  { label: 'Type Safety', value: 'Static + T?', note: 'Compile-time null checks & 40 diagnostics' },
];

export const GALLERY_TABS: GalleryTab[] = [
  {
    id: 'inputs',
    label: 'Forms & Inputs',
    title: 'Labels, Text Inputs, Passwords, Dropdowns, Toggle, Checkboxes & Textareas',
    summary:
      'Use familiar form tags with placeholder, disabled, readonly, and native Tab navigation. Give any widget an id="..." to read or update it directly in <script>.',
    image: './images/controls/controls-forms.png',
    imageAlt:
      'Real Windows 11 screenshot of Waml native form controls: h1, input, password, number spinner, editable select, checkbox, toggle switch, radio group, link, textarea, shield button, and multi-part statusbar',
    caption: 'Real Windows 11 capture of Waml form controls with Common Controls v6, Per-Monitor DPI v2, and Tab navigation.',
    codeLabel: 'profile-form.waml',
    code: `<window title="User Profile" width=420>
  <label>Display name:</label>
  <input id="nameIn" placeholder="Enter your name..." />

  <label>Password:</label>
  <password id="pwdIn" placeholder="Minimum 8 characters" />

  <label>Role:</label>
  <select id="role" value=0 onchange="onRoleChanged()">
    <option>Developer</option>
    <option>Designer</option>
    <option>Administrator</option>
  </select>

  <checkbox id="agree" checked>Accept terms of use</checkbox>
  <textarea id="bio" readonly>Account preview appears here...</textarea>

  <row>
    <button onclick="saveProfile()">Save Profile</button>
    <button onclick="close()">Cancel</button>
  </row>
</window>

<script>
  function onRoleChanged() {
    bio.value = "Selected role index: " + String(role.index);
  }

  function saveProfile() {
    let name: string = nameIn.value.trim();
    if (name == "") {
      warn("Please enter a display name.", "Missing Field");
      nameIn.focus();
      return;
    }
    if (!agree.checked) {
      warn("Please accept the terms first.", "Profile");
      return;
    }
    alert("Saved profile for " + name + "!", "Profile");
  }
</script>`,
    tips: [
      'placeholder works on <input> and <password>; readonly works on <input>, <password>, and <textarea>.',
      'Tab, Shift+Tab, Enter, and Esc focus cycling work automatically across all controls.',
    ],
  },
  {
    id: 'ranges',
    label: 'Sliders & Pickers',
    title: 'Progress Bars, Sliders, Date Pickers, Calendars, IP Inputs & Hotkeys',
    summary:
      'Bind sliders and progress bars directly to reactive state variables, or collect dates, times, and IPv4 addresses with native Windows pickers.',
    image: './images/controls/controls-ranges-pickers.png',
    imageAlt:
      'Real Windows 11 screenshot of Waml progress bar, indeterminate marquee, trackbar slider, IPv4 box, hotkey box, scrollbar, date picker, time picker, and month calendar',
    caption: 'Real Windows 11 capture of native progress bars, sliders, ISO date/time pickers, calendar, IP input, and hotkey capture.',
    codeLabel: 'audio-settings.waml',
    code: `<window title="Audio & Schedule" width=440>
  <label>Master volume: {{volume}}%</label>
  <progress value={{volume}} />
  <slider id="volSlider" value=60 onchange="volume = volSlider.value;" />

  <label>Release date:</label>
  <datepicker id="dueDate" />

  <label>Target host:</label>
  <ip id="serverIp" value="127.0.0.1" />

  <button onclick="applySettings()">Apply</button>
</window>

<script>
  state volume: int = 60;

  function applySettings() {
    info("Volume: " + String(volume) + "% | Host: " + serverIp.value, "Applied");
  }
</script>`,
    tips: [
      'Mutating state volume updates both the <label> and <progress value={{volume}} /> immediately.',
    ],
  },
  {
    id: 'collections',
    label: 'Lists, Tabs & Trees',
    title: 'Listboxes, Tabs, Trees, and Tables with Double-Click Events',
    summary:
      'Populate items declaratively with <option> or dynamically with .add(), .remove(), and .clear(). Listen to onchange and ondblclick.',
    image: './images/controls/controls-collections.png',
    imageAlt:
      'Real Windows 11 screenshot of Waml toolbar, tabs, table with row checkboxes, expanded treeview, single and multi-select listbox, commandlink, splitbutton, splitter, and color-coded richedit',
    caption: 'Real Windows 11 capture of toolbar, tabs, checkbox table, tree view, listboxes, commandlink, splitbutton, splitter, and richedit.',
    codeLabel: 'file-browser.waml',
    code: `<window title="Workspace Browser" width=500 height=340 resizable="true">
  <tabs id="nav" onchange="onTab()">
    <option>Source</option>
    <option>Builds</option>
  </tabs>
  <listbox id="files" anchor="fill" ondblclick="openItem()">
    <option>app.waml</option>
    <option>utils.waml</option>
  </listbox>
  <statusbar id="sb">Double-click an item to inspect it</statusbar>
</window>

<script>
  function onTab() {
    sb.text = "Switched to tab #" + String(nav.index);
  }
  function openItem() {
    if (files.index >= 0) {
      info("Opening item index " + String(files.index), "Workspace");
    }
  }
</script>`,
    tips: [
      'Use anchor="fill" with resizable="true" so lists grow smoothly when the user resizes the window.',
    ],
  },
  {
    id: 'panels',
    label: 'Panels, Dropzone & Toggle',
    title: 'Styled Surface Cards, Drag-and-Drop Targets, Toggle Switches & Scrollviews',
    summary:
      'Group KPIs and settings inside colored <panel bg="#..." border> cards with seamless transparent labels, accept Explorer files with <dropzone>, and render DPI-aware pill switches with <toggle>.',
    image: './images/controls/controls-panels.png',
    imageAlt:
      'Real Windows 11 screenshot of Waml colored panel cards, dashed file dropzone, ON/OFF toggle switches, scrollable viewport, and multi-part statusbar',
    caption: 'Real Windows 11 capture of <panel>, <dropzone>, <toggle>, <scrollview>, and multi-part <statusbar>.',
    codeLabel: 'dashboard-cards.waml',
    code: `<window title="Surface Cards" width=620 height=390>
  <panel x=16 y=16 w=188 h=96 bg="#EEF4FF" border>
    <label x=14 y=12 color="#1E40AF" bold>BINARY SIZE</label>
    <h1 x=14 y=34 color="#1E3A8A">25.6 KB</h1>
  </panel>
  <dropzone x=16 y=128 w=290 h=92 ondrop="onDrop()">
    Drop a file here
  </dropzone>
  <toggle id="tg" x=324 y=128 checked="true">Hardware acceleration</toggle>
  <scrollview x=16 y=236 w=588 h=90 scrollable>
    <label>Row 1 — Mouse wheel &amp; WM_VSCROLL supported</label>
  </scrollview>
  <statusbar id="sb" parts="220,160,-1" />
</window>

<script>
  function onDrop() {
    sb.setPart(0, event.file);
  }
</script>`,
    tips: [
      'Labels inside <panel> render transparently over your custom bg="#RRGGBB" surface in both Light and Dark Mode.',
      'Use <dropzone ondrop="..."> to read the dropped file path directly from event.file.',
    ],
  },
  {
    id: 'unicode',
    label: 'Unicode & High-DPI',
    title: 'Full Unicode Text and Crisp High-DPI Scaling',
    summary:
      'Write Bangla, Japanese, Arabic, or multi-language interfaces naturally. Text controls scale cleanly for large multi-kilobyte documents and high-DPI monitors.',
    image: './images/controls/controls-unicode.png',
    imageAlt: 'Real Windows 11 screenshot of Waml Unicode GUI displaying Bangla, Japanese, Arabic, and English text crisply',
    caption: 'Real Windows 11 capture of UTF-16LE Unicode rendering across title bar, headings, labels, inputs, and textarea.',
    codeLabel: 'multilingual.waml',
    code: `<window title="Waml Unicode — বাংলা / 日本語" width=460 height=220>
  <label id="greet">স্বাগতম! こんにちは! مرحبا!</label>
  <textarea id="notes" anchor="fill">Type or paste any Unicode text here...</textarea>
</window>`,
    tips: [
      'Console tools (<console />) also configure UTF-8 output automatically.',
    ],
  },
  {
    id: 'dark-gfx',
    label: 'Dark Mode & Canvas',
    title: 'Windows 11 Dark Mode, 2D <canvas>, and Single-EXE embed: Images',
    summary:
      'Turn on native Windows 11 dark title bars and controls with theme="dark", draw charts or custom visuals on <canvas>, and pack PNG/JPG files straight inside your .exe with embed:.',
    image: './images/controls/controls-dark-canvas.png',
    imageAlt: 'Real Windows 11 Dark Mode screenshot of Waml Dark Studio Dashboard with embedded PNG emblem, 2D Canvas bar chart, toggle switch, dark input, button, dropzone, and progress bar',
    caption: 'Real Windows 11 Dark Mode capture showing an embedded PNG logo, double-buffered <canvas> chart, <panel>, <toggle>, and <dropzone>.',
    codeLabel: 'dark-canvas.waml',
    code: `<window title="Dark Studio" width=460 height=290 theme="dark" onload="drawScene()">
  <img id="logo" src="embed:logo.png" x=16 y=16 w=48 h=48 />
  <canvas id="cv" x=80 y=16 w=360 h=190 />
  <button x=16 y=220 w=140 h=32 onclick="drawScene()">Redraw</button>
</window>

<script>
  function drawScene() {
    cv.clear(0x18181B);
    cv.fillRect(16, 16, 120, 64, 0x2563EB);
    cv.drawRect(16, 16, 120, 64, 0x93C5FD);
    cv.fillCircle(235, 78, 40, 0x0F766E);
    cv.drawText(16, 128, "Flicker-free 2D Canvas in Dark Mode", 0xF8FAFC);
  }
</script>`,
    tips: [
      'Any missing embed: image path is caught immediately at compile time with error E0403.',
    ],
  },
];

export const FAQ_ITEMS: FaqItem[] = [
  {
    q: 'Can Waml compile an existing HTML, CSS, or React web app?',
    a: 'No. Waml is a native Windows programming language that uses familiar HTML-like tags and JS/TS-like syntax to make desktop development fast to learn. It does not bundle a browser engine, CSS renderer, or Node.js runtime.',
  },
  {
    q: 'What do my users need installed to run an app I build with Waml?',
    a: 'Nothing beyond 64-bit Windows (Windows 10 or 11 recommended). Your compiled app is a single 25–47 KB .exe file with no installer dependencies, no .NET/WebView2 downloads, and no runtime DLLs to distribute.',
  },
  {
    q: 'Do I need to install a C compiler, linker, or Visual Studio?',
    a: 'No. Once you download waml.exe, running `waml app.waml` compiles your source directly into a runnable Windows executable.',
  },
  {
    q: 'Can I bundle images and custom icons into the single .exe?',
    a: 'Yes. Pass `--icon app.ico` for your app icon and prefix image paths with `embed:` (for example `<img src="embed:logo.png" />`) to pack PNG, JPEG, or BMP files right inside the executable.',
  },
  {
    q: 'Does Waml support databases, HTTPS APIs, and background tasks out of the box?',
    a: 'Yes. Local SQLite3 (`db.*`), HTTPS/HTTP (`http.*`), JSON (`json.*`), file/clipboard/process APIs (`fs.*`, `env.*`, `clipboard.*`, `process.*`), and background worker threads (`task.run`, `task.spawn`) are built in and only included in your .exe when you call them.',
  },
  {
    q: 'Can I build CLI tools or Windows background services instead of GUI apps?',
    a: 'Yes. Use `<console />` (or `--cli`) for terminal tools, `<daemon>` for silent system-tray background monitors, and `<service>` for Windows Service Control Manager (SCM) services.',
  },
];
