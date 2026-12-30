import type { ControlDocSpec, ControlFamilyMeta } from '../types';

export const CONTROL_FAMILIES: ControlFamilyMeta[] = [
  {
    id: 'actions',
    title: 'Actions & Typography',
    shortTitle: 'Actions & Text',
    summary:
      'Headings, labels, push buttons, UAC shield triggers, Vista+ command links, split buttons, and native hyperlinks.',
    doodle: './images/doodles/doodle-actions.jpg',
    doodleAlt:
      'Hand-drawn anatomy doodle explaining h1-h3 heading hierarchy, push buttons with UAC shield cue, command link title and note structure, split button primary and menu zones, and hyperlink.',
    doodleCaption:
      'Anatomy & visual hierarchy of typography, buttons, command links, split buttons, and links.',
  },
  {
    id: 'inputs',
    title: 'Form Inputs & Selection',
    shortTitle: 'Form Inputs',
    summary:
      'Single-line text boxes, masked passwords, numeric spinners, multiline editors, dropdowns, checkboxes, radio groups, and modern pill toggle switches.',
    doodle: './images/doodles/doodle-inputs.jpg',
    doodleAlt:
      'Hand-drawn anatomy doodle comparing text input, password, number spinner, editable select, and choosing between checkbox, radio group, and toggle switch.',
    doodleCaption:
      'Form control anatomy and when to choose checkbox vs. radio group vs. instant toggle switch.',
  },
  {
    id: 'ranges',
    title: 'Ranges, Progress & Pickers',
    shortTitle: 'Ranges & Pickers',
    summary:
      'Determinate and marquee progress bars, ranged trackbar sliders, scrollbars, ISO date/time pickers, month calendars, IPv4 boxes, and hotkey capture fields.',
    doodle: './images/doodles/doodle-ranges-pickers.svg',
    doodleAlt:
      'Hand-drawn anatomy doodle explaining determinate vs indeterminate progress bars, ranged sliders, ISO date/time pickers, calendar, IPv4 octets, and hotkey capture.',
    doodleCaption:
      'Known vs. unknown progress indicators, ranged sliders, and native ISO 8601 date/time pickers.',
  },
  {
    id: 'collections',
    title: 'Collections, Trees & Tables',
    shortTitle: 'Collections',
    summary:
      'Action toolbars, tabbed views with automatic panel switching, single- and multi-select listboxes, hierarchical tree views, and multi-column checkbox tables.',
    doodle: './images/doodles/doodle-collections.jpg',
    doodleAlt:
      'Hand-drawn anatomy doodle explaining toolbars, tabs with automatic tab panels, checkbox tables, expandable trees, and single vs multi-select listboxes.',
    doodleCaption:
      'Structured navigation and data presentation across toolbars, tabs, tables, trees, and listboxes.',
  },
  {
    id: 'containers',
    title: 'Containers, Layout & Dropzone',
    shortTitle: 'Containers',
    summary:
      'Styled surface cards, titled group frames, horizontal rules, scrollable viewports, live two-pane splitters, native file drop zones, and multi-part status bars.',
    doodle: './images/doodles/doodle-containers.svg',
    doodleAlt:
      'Hand-drawn anatomy doodle explaining colored panel cards, group frames, resizable two-pane splitters, clipped scrollview viewports, dashed file dropzones, and multi-part statusbars.',
    doodleCaption:
      'Visual grouping, master-detail splitters, scrollable viewports, Explorer drag-and-drop, and status panes.',
  },
  {
    id: 'graphics',
    title: 'Graphics, Media & Rich Text',
    shortTitle: 'Graphics & Rich Text',
    summary:
      'GDI+ image viewers (disk or single-EXE embedded), double-buffered 2D drawing canvases, and color-coded rich text / log viewers.',
    doodle: './images/doodles/doodle-graphics-state.svg',
    doodleAlt:
      'Hand-drawn anatomy doodle explaining disk vs embedded img resources, off-screen double-buffered canvas BitBlt, color-coded richedit logs, and dependency-tracked reactive state with focus guard.',
    doodleCaption:
      'Embedded image loading, zero-flicker BitBlt canvas compositing, rich logs, and reactive state flow.',
  },
];

export const CONTROL_DOCS: ControlDocSpec[] = [
  // =========================================================================
  // 1. ACTIONS & TYPOGRAPHY (5 controls)
  // =========================================================================
  {
    id: 'ctrl-label',
    tag: '<label>',
    name: 'Label & Headings',
    aliases: ['<h1>', '<h2>', '<h3>', '<p>', '<span>', '<lbl>'],
    family: 'actions',
    win32Class: 'STATIC (SS_LEFT / SS_CENTER / SS_RIGHT)',
    picture: './images/controls/item-label.png',
    pictureAlt: 'Real Windows 11 screenshot of a bold blue Waml heading/label control',
    summary:
      'Displays static text, form field captions, or typographic headings. Semantic tags <h1> (18pt bold), <h2> (14pt bold), and <h3> (12pt bold) automatically scale across monitor DPI changes.',
    whenToUse: [
      'Use <h1>–<h3> to establish clear visual hierarchy at the top of windows, dialogs, and panels.',
      'Pair <label> with form controls or bind reactive {{state}} templates for live status readouts.',
      'Use color="#RRGGBB" and bold sparingly to highlight secondary metadata or KPI metrics.',
    ],
    avoidWhen: [
      'Do not use <label> for clickable actions — use <button> or <a> so keyboard users can Tab to it.',
      'Do not use <label> for multi-line selectable or copyable text — use <textarea readonly> instead.',
    ],
    attributes: [
      { name: 'text / title / label', type: 'string | {{state}}', defaultVal: 'inner text', desc: 'Displayed text or reactive mustache template.' },
      { name: 'bold', type: 'bool', defaultVal: 'false (true on h1–h3)', desc: 'Renders text in Segoe UI Bold (FW_BOLD).' },
      { name: 'size', type: 'int (pt)', defaultVal: '9 (18/14/12 on h1–h3)', desc: 'Font point size, automatically scaled per monitor DPI.' },
      { name: 'color', type: '#RRGGBB', defaultVal: 'theme text', desc: 'Custom foreground text color (also works transparently inside <panel>).' },
      { name: 'align', type: 'left | center | right', defaultVal: 'left', desc: 'Horizontal text alignment.' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Initial or reactive visibility.' },
    ],
    scriptApi: [
      { member: 'lbl.text / lbl.value', returns: 'string', desc: 'Read or update the displayed label text.' },
      { member: 'lbl.show() / lbl.hide()', returns: 'void', desc: 'Show or hide the control dynamically.' },
    ],
    events: [],
    keyboard: 'Non-focusable static text; skipped during Tab navigation. Custom fonts recreate automatically on WM_DPICHANGED.',
    exampleLabel: 'headings-and-labels.waml',
    exampleCode: `<window title="Typography" width="420">
  <h1>Account Overview</h1>
  <label color="#555555">Signed in as {{user}}</label>
  <h2 bold color="#1E40AF">Active Plan</h2>
  <label id="status">Status: Healthy</label>
</window>

<script>
  state user: string = "Ada Lovelace";
</script>`,
  },
  {
    id: 'ctrl-button',
    tag: '<button>',
    name: 'Push Button',
    aliases: ['<btn>', '<input type="button">'],
    family: 'actions',
    win32Class: 'BUTTON (BS_PUSHBUTTON)',
    picture: './images/controls/item-button.png',
    pictureAlt: 'Real Windows 11 screenshot of a native Waml push button with Windows UAC shield badge',
    summary:
      'Triggers an immediate command or submits a form. Supports native Windows UAC shield elevation badges (shield), reactive disabled={{flag}} state, and custom typography.',
    whenToUse: [
      'Use for primary and secondary actions such as Save, Cancel, Run, or Apply.',
      'Add shield whenever clicking the button will trigger uac.elevate() or an admin operation.',
      'Disable actions during background work using disabled={{busy}}.',
    ],
    avoidWhen: [
      'Avoid using plain <button> when an action needs a detailed subtitle explanation — use <commandlink>.',
      'Avoid stacking 5+ buttons in a row for export formats — use <splitbutton> or <toolbar>.',
    ],
    attributes: [
      { name: 'text / title / label', type: 'string | {{state}}', defaultVal: 'inner text', desc: 'Button caption.' },
      { name: 'shield', type: 'bool', defaultVal: 'false', desc: 'Displays the native Windows UAC shield icon (BCM_SETSHIELD).' },
      { name: 'disabled', type: 'bool | {{flag}}', defaultVal: 'false', desc: 'Prevents clicks and dims the button.' },
      { name: 'onclick', type: 'JS expression / call', defaultVal: '—', desc: 'Handler executed on click or keyboard activation.' },
      { name: 'bold / size / color', type: 'style', defaultVal: 'default', desc: 'Custom font weight, point size, or text color.' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Controls visibility.' },
    ],
    scriptApi: [
      { member: 'btn.text', returns: 'string', desc: 'Get or set the button label.' },
      { member: 'btn.enable() / btn.disable()', returns: 'void', desc: 'Enable or disable interaction.' },
      { member: 'btn.focus() / btn.show() / btn.hide()', returns: 'void', desc: 'Manage keyboard focus and visibility.' },
    ],
    events: [{ name: 'onclick', trigger: 'Fires on BN_CLICKED (mouse click, Spacebar, or Enter when focused).' }],
    keyboard: 'Included in Tab order (WS_TABSTOP). Press Space or Enter to activate; skipped when disabled.',
    exampleLabel: 'button-uac.waml',
    exampleCode: `<window title="Actions" width="380">
  <row>
    <button id="btnSave" onclick="save()" disabled="{{saving}}">Save</button>
    <button shield onclick="uac.elevate()">Restart as Admin</button>
  </row>
</window>

<script>
  state saving: bool = false;
  function save() {
    saving = true;
    info("Saved changes", "Actions");
    saving = false;
  }
</script>`,
  },
  {
    id: 'ctrl-commandlink',
    tag: '<commandlink>',
    name: 'Command Link',
    aliases: [],
    family: 'actions',
    win32Class: 'BUTTON (BS_COMMANDLINK)',
    picture: './images/controls/item-commandlink.png',
    pictureAlt: 'Real Windows 11 screenshot of a native Vista+ command link with arrow icon, bold title, and note subtitle',
    summary:
      'Modern Windows action button featuring a leading blue arrow icon (or UAC shield), a prominent primary title, and an optional explanatory note line underneath.',
    whenToUse: [
      'Use inside wizards, setup assistants, or choice dialogs where each option needs a one-line explanation.',
      'Combine with shield for high-impact administrative choices (e.g., Install Service, Repair Driver).',
    ],
    avoidWhen: [
      'Do not use inside compact toolbars or dense inline rows — command links need ~54–64px height.',
    ],
    attributes: [
      { name: 'text / title', type: 'string', defaultVal: 'inner text', desc: 'Primary bold action label.' },
      { name: 'note', type: 'string', defaultVal: '""', desc: 'Secondary descriptive subtitle set via BCM_SETNOTE.' },
      { name: 'shield', type: 'bool', defaultVal: 'false', desc: 'Replaces the arrow icon with the native UAC shield badge.' },
      { name: 'onclick', type: 'JS handler', defaultVal: '—', desc: 'Runs when the command link is clicked.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Interactive and visibility state.' },
    ],
    scriptApi: [
      { member: 'cl.text', returns: 'string', desc: 'Get or set the main title text.' },
      { member: 'cl.enable() / cl.disable()', returns: 'void', desc: 'Toggle enabled state.' },
    ],
    events: [{ name: 'onclick', trigger: 'Fires on BN_CLICKED.' }],
    keyboard: 'Full Tab navigation (WS_TABSTOP) with Space/Enter activation.',
    exampleLabel: 'commandlink-wizard.waml',
    exampleCode: `<window title="Setup Wizard" width="380">
  <h2>Choose installation mode</h2>
  <commandlink w="340" h="64" note="Installs only for your Windows account" onclick="installUser()">
    Standard Install
  </commandlink>
  <commandlink w="340" h="64" shield note="Installs as a background Windows Service" onclick="uac.elevate()">
    System Service Install
  </commandlink>
</window>

<script>
  function installUser() { info("Installing for current user...", "Setup"); }
</script>`,
  },
  {
    id: 'ctrl-splitbutton',
    tag: '<splitbutton>',
    name: 'Split Button',
    aliases: [],
    family: 'actions',
    win32Class: 'BUTTON (BS_SPLITBUTTON)',
    picture: './images/controls/item-splitbutton.png',
    pictureAlt: 'Real Windows 11 screenshot of a native split button showing Export and a dropdown chevron',
    summary:
      'Combines a default one-click primary action on the left with a dropdown chevron on the right that opens a native popup menu of secondary <item> choices.',
    whenToUse: [
      'Use when one action is used 80% of the time (e.g., Export CSV) while 2–5 secondary variants (JSON, SQL, Print) belong in a compact dropdown.',
    ],
    avoidWhen: [
      'Do not use when there is no clear default action — use a regular <menu> or <select> instead.',
    ],
    attributes: [
      { name: 'text / title', type: 'string', defaultVal: '""', desc: 'Primary button label (place in text="..." since body holds <item> children).' },
      { name: 'onclick', type: 'JS handler', defaultVal: '—', desc: 'Runs when the main left portion of the button is clicked.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Enabled and visibility state.' },
    ],
    scriptApi: [
      { member: 'sb.text', returns: 'string', desc: 'Read or change the button caption.' },
      { member: 'sb.enable() / sb.disable()', returns: 'void', desc: 'Toggle availability.' },
    ],
    events: [
      { name: 'onclick', trigger: 'Fires when the primary left area is clicked.' },
      { name: '<item onclick>', trigger: 'Each child <item title="..." onclick="..." /> fires when chosen from the dropdown menu.' },
    ],
    keyboard: 'Tab-focusable; Space/Enter runs primary onclick, Down Arrow opens the attached dropdown menu.',
    exampleLabel: 'splitbutton-export.waml',
    exampleCode: `<window title="Report" width="320">
  <splitbutton id="exp" w="140" h="32" text="Export" onclick="exportCsv()">
    <item title="Export as CSV" onclick="exportCsv()" />
    <item title="Export as JSON" onclick="exportJson()" />
    <hr />
    <item title="Copy to Clipboard" onclick="clipboard.set('id,name')" />
  </splitbutton>
</window>

<script>
  function exportCsv() { info("Exported CSV", "Report"); }
  function exportJson() { info("Exported JSON", "Report"); }
</script>`,
  },
  {
    id: 'ctrl-link',
    tag: '<a>',
    name: 'Hyperlink',
    aliases: ['<link>'],
    family: 'actions',
    win32Class: 'SysLink',
    picture: './images/controls/item-link.png',
    pictureAlt: 'Real Windows 11 screenshot of a blue underlined native SysLink hyperlink',
    summary:
      'Native Windows SysLink control that renders an accessible blue underlined link for opening URLs, local paths, or triggering lightweight navigation actions.',
    whenToUse: [
      'Use for external documentation links (openUrl(...)), release notes, or secondary navigation inside forms and about dialogs.',
    ],
    avoidWhen: [
      'Do not use <a> for destructive or data-mutating commands like Delete or Submit — use <button>.',
    ],
    attributes: [
      { name: 'text / title', type: 'string', defaultVal: 'inner text', desc: 'Visible hyperlink text.' },
      { name: 'onclick', type: 'JS handler', defaultVal: '—', desc: 'Handler called on NM_CLICK / NM_RETURN.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Enabled and visibility state.' },
    ],
    scriptApi: [
      { member: 'lnk.text', returns: 'string', desc: 'Read or update link caption.' },
      { member: 'lnk.show() / lnk.hide()', returns: 'void', desc: 'Show or hide the link.' },
    ],
    events: [{ name: 'onclick', trigger: 'Fires via WM_NOTIFY (NM_CLICK or Enter key NM_RETURN).' }],
    keyboard: 'Focusable with Tab; activates on Enter.',
    exampleLabel: 'hyperlink.waml',
    exampleCode: `<window title="About Waml" width="360">
  <label>Waml v3.0 — Native Win32 Compiler</label>
  <a onclick="openUrl('https://nadermkhan.github.io/waml/')">Read the official documentation</a>
</window>`,
  },

  // =========================================================================
  // 2. FORM INPUTS & SELECTION (8 controls)
  // =========================================================================
  {
    id: 'ctrl-input',
    tag: '<input>',
    name: 'Text & Typed Input',
    aliases: ['<input type="text|number|password|checkbox|radio|range|date|time|button">'],
    family: 'inputs',
    win32Class: 'EDIT (ES_AUTOHSCROLL; + msctls_updown32 when type="number")',
    picture: './images/controls/item-input.png',
    pictureAlt: 'Real Windows 11 screenshot of a native Waml text input box with placeholder text',
    summary:
      'Single-line editable text box with native cue-banner placeholders, live oninput filtering, readonly mode, and HTML type="..." shorthands including type="number" (auto-buddied up/down spinner) and type="time".',
    whenToUse: [
      'Use for short single-line values: names, emails, search queries, file paths, or bounded numbers (type="number" min/max).',
      'Bind value={{state}} freely — Waml’s focus guard prevents background state updates from clobbering active typing or resetting the caret.',
    ],
    avoidWhen: [
      'Do not use <input> for multi-line paragraphs or logs — use <textarea> or <richedit>.',
      'Do not use plain <input> for secrets — use <password> or <input type="password">.',
    ],
    attributes: [
      { name: 'type', type: 'text|number|password|checkbox|radio|range|date|time|button', defaultVal: 'text', desc: 'Selects HTML-aligned control behavior (order-independent).' },
      { name: 'value / text', type: 'string | {{state}}', defaultVal: '""', desc: 'Initial text or reactive binding.' },
      { name: 'placeholder', type: 'string', defaultVal: '""', desc: 'Native Windows cue banner (EM_SETCUEBANNER) hidden while focused.' },
      { name: 'min / max', type: 'int', defaultVal: '0 / 100', desc: 'Numeric bounds when type="number".' },
      { name: 'readonly / disabled', type: 'bool | {{flag}}', defaultVal: 'false', desc: 'Read-only (copyable) or fully disabled.' },
      { name: 'oninput / onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires on EN_CHANGE whenever text changes.' },
    ],
    scriptApi: [
      { member: 'inp.value / inp.text', returns: 'string', desc: 'Read or set full dynamic UTF-8 text (no 4 KB cap).' },
      { member: 'inp.focus() / inp.enable() / inp.disable()', returns: 'void', desc: 'Focus or toggle availability.' },
    ],
    events: [
      { name: 'oninput', trigger: 'Fires live on every keystroke (EN_CHANGE).' },
      { name: 'onchange', trigger: 'Alias for EN_CHANGE updates.' },
    ],
    keyboard: 'Full Win32 EDIT shortcuts (Ctrl+A/C/V/X/Z, Home/End, Shift selection) and Tab navigation.',
    exampleLabel: 'input-search.waml',
    exampleCode: `<window title="Quick Search" width="400">
  <input id="q" placeholder="Type to filter..." oninput="onType()" />
  <label id="preview">Query: (empty)</label>
</window>

<script>
  function onType() {
    preview.text = "Query: " + q.value;
  }
</script>`,
  },
  {
    id: 'ctrl-password',
    tag: '<password>',
    name: 'Password Input',
    aliases: ['<pass>', '<input type="password">'],
    family: 'inputs',
    win32Class: 'EDIT (ES_PASSWORD)',
    picture: './images/controls/item-password.png',
    pictureAlt: 'Real Windows 11 screenshot of a native masked password input showing bullet dots',
    summary:
      'Single-line text box that masks entered characters with native Windows password bullets while keeping the real UTF-8 string accessible in script.',
    whenToUse: [
      'Use for passwords, API tokens, passphrases, or secrets passed into crypto.protect() or http.setHeader().',
    ],
    avoidWhen: [
      'Do not store plaintext secrets in unencrypted files — wrap with crypto.protect() (Windows DPAPI) first.',
    ],
    attributes: [
      { name: 'value / text', type: 'string', defaultVal: '""', desc: 'Initial masked text.' },
      { name: 'placeholder', type: 'string', defaultVal: '""', desc: 'Native cue banner shown when empty.' },
      { name: 'disabled / readonly / visible', type: 'bool | {{flag}}', defaultVal: 'false / false / true', desc: 'Interactive and visibility flags.' },
      { name: 'oninput / onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires on EN_CHANGE.' },
    ],
    scriptApi: [
      { member: 'pw.value / pw.text', returns: 'string', desc: 'Read or replace the secret string.' },
      { member: 'pw.focus() / pw.clear()', returns: 'void', desc: 'Focus or clear the field.' },
    ],
    events: [{ name: 'oninput / onchange', trigger: 'Fires on EN_CHANGE.' }],
    keyboard: 'Blocks Ctrl+C copy out of the masked box automatically (native Windows ES_PASSWORD security).',
    exampleLabel: 'password-login.waml',
    exampleCode: `<window title="Sign In" width="360">
  <label>API Token</label>
  <password id="tok" placeholder="Enter token..." />
  <button onclick="login()">Connect</button>
</window>

<script>
  function login() {
    if (tok.value.length == 0) { warn("Token required", "Sign In"); return; }
    info("Token length: " + String(tok.value.length), "Sign In");
  }
</script>`,
  },
  {
    id: 'ctrl-textarea',
    tag: '<textarea>',
    name: 'Multiline Textarea',
    aliases: ['<memo>'],
    family: 'inputs',
    win32Class: 'EDIT (ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL)',
    picture: './images/controls/item-textarea.png',
    pictureAlt: 'Real Windows 11 screenshot of a multiline scrollable Waml textarea',
    summary:
      'Scrollable multi-line text editor backed by dynamically sized UTF-8/UTF-16LE heap buffers, supporting large multi-kilobyte documents without truncation.',
    whenToUse: [
      'Use for notes, JSON/CSV payloads, commit messages, or plain-text editors paired with anchor="fill".',
      'Use readonly for selectable, copyable plain-text output.',
    ],
    avoidWhen: [
      'Do not use <textarea> when you need per-line syntax or status colors — use <richedit>.',
    ],
    attributes: [
      { name: 'value / text', type: 'string | {{state}}', defaultVal: 'inner text', desc: 'Initial multi-line content.' },
      { name: 'readonly / disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / false / true', desc: 'Editing and visibility flags.' },
      { name: 'bold / size / color', type: 'style', defaultVal: '9pt Segoe UI', desc: 'Custom font styling.' },
      { name: 'oninput / onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires on EN_CHANGE.' },
    ],
    scriptApi: [
      { member: 'ed.value / ed.text', returns: 'string', desc: 'Read or write arbitrarily large UTF-8 text.' },
      { member: 'ed.clear() / ed.focus()', returns: 'void', desc: 'Clear contents or move caret into editor.' },
    ],
    events: [{ name: 'oninput / onchange', trigger: 'Fires on EN_CHANGE.' }],
    keyboard: 'Enter inserts a new line (ES_WANTRETURN); Ctrl+Tab or Tab cycles focus cleanly.',
    exampleLabel: 'textarea-editor.waml',
    exampleCode: `<window title="Scratchpad" width="480" height="300" resizable="true">
  <textarea id="pad" anchor="fill" oninput="updateCount()">Start writing here...</textarea>
  <statusbar id="sb">Ready</statusbar>
</window>

<script>
  function updateCount() {
    sb.text = "Characters: " + String(pad.value.length);
  }
</script>`,
  },
  {
    id: 'ctrl-checkbox',
    tag: '<checkbox>',
    name: 'Checkbox',
    aliases: ['<chk>', '<input type="checkbox">'],
    family: 'inputs',
    win32Class: 'BUTTON (BS_AUTOCHECKBOX)',
    picture: './images/controls/item-checkbox.png',
    pictureAlt: 'Real Windows 11 screenshot of a checked native Windows checkbox',
    summary:
      'Standard boolean selection box for multi-select option lists and form settings committed on Save/Apply. Supports reactive checked={{flag}} binding.',
    whenToUse: [
      'Use when users can turn multiple independent options on or off before clicking Save/OK.',
      'Bind checked={{flag}} to synchronize checkbox state with reactive state variables.',
    ],
    avoidWhen: [
      'Do not use <checkbox> for mutually exclusive choices — use <radiogroup> with <radio>.',
      'For instant-effect settings outside Save/Cancel forms, prefer <toggle>.',
    ],
    attributes: [
      { name: 'text / title', type: 'string', defaultVal: 'inner text', desc: 'Caption beside the checkbox.' },
      { name: 'checked', type: 'bool | {{flag}}', defaultVal: 'false', desc: 'Initial or reactive checked state.' },
      { name: 'onclick / onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires when toggled.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'chk.checked / chk.value', returns: 'bool / int', desc: 'Read or write checked state (BM_GETCHECK / BM_SETCHECK).' },
      { member: 'chk.text', returns: 'string', desc: 'Read or update caption.' },
    ],
    events: [{ name: 'onclick / onchange', trigger: 'Fires on BN_CLICKED.' }],
    keyboard: 'Tab-focusable; press Spacebar to toggle checked state.',
    exampleLabel: 'checkbox-reactive.waml',
    exampleCode: `<window title="Export Options" width="360">
  <checkbox id="incHdr" checked="{{headers}}" onchange="headers = incHdr.checked">Include CSV headers</checkbox>
  <button onclick="headers = !headers">Toggle via State</button>
</window>

<script>
  state headers: bool = true;
</script>`,
  },
  {
    id: 'ctrl-radio',
    tag: '<radio>',
    name: 'Radio Button & Group',
    aliases: ['<radiogroup>', '<input type="radio">'],
    family: 'inputs',
    win32Class: 'BUTTON (BS_AUTORADIOBUTTON + WS_GROUP)',
    picture: './images/controls/item-radio.png',
    pictureAlt: 'Real Windows 11 screenshot of a selected native radio button',
    summary:
      'Mutually exclusive option selector. Wrap each independent set of radio buttons inside <radiogroup> so Waml automatically sets WS_GROUP on the first item.',
    whenToUse: [
      'Use when the user must choose exactly one option out of 2–5 visible choices.',
      'Always wrap multiple separate sets in distinct <radiogroup> blocks.',
    ],
    avoidWhen: [
      'Do not use radio buttons for 6+ options — use <select> or <listbox> to save vertical space.',
      'Do not use a single standalone radio button — use <checkbox> or <toggle>.',
    ],
    attributes: [
      { name: 'text / title', type: 'string', defaultVal: 'inner text', desc: 'Option caption.' },
      { name: 'checked', type: 'bool | {{flag}}', defaultVal: 'false', desc: 'Initial or reactive selected state.' },
      { name: 'onclick / onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires when chosen.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'r.checked', returns: 'bool', desc: 'Returns true if this radio button is currently selected.' },
    ],
    events: [{ name: 'onclick / onchange', trigger: 'Fires on BN_CLICKED.' }],
    keyboard: 'Tab enters the group at the selected radio; Up/Down/Left/Right arrows switch selection within the <radiogroup>.',
    exampleLabel: 'radiogroup.waml',
    exampleCode: `<window title="Density" width="320">
  <label bold>Layout spacing</label>
  <radiogroup>
    <radio id="rStd" checked="true" onchange="pick()">Standard</radio>
    <radio id="rCmp" onchange="pick()">Compact</radio>
  </radiogroup>
  <label id="out">Selected: Standard</label>
</window>

<script>
  function pick() {
    if (rStd.checked) { out.text = "Selected: Standard"; }
    else { out.text = "Selected: Compact"; }
  }
</script>`,
  },
  {
    id: 'ctrl-toggle',
    tag: '<toggle>',
    name: 'Toggle Switch',
    aliases: ['<switch>'],
    family: 'inputs',
    win32Class: 'WamlToggleClass (DPI-aware owner-drawn pill switch)',
    picture: './images/controls/item-toggle.png',
    pictureAlt: 'Real Windows 11 screenshot of a native blue ON pill toggle switch labeled Hardware acceleration',
    summary:
      'Modern On/Off pill switch rendered natively with RoundRect + Ellipse + ClearType text, scaled per monitor DPI and automatically themed for Windows 11 Light and Dark Mode.',
    whenToUse: [
      'Use in settings panels when flipping a switch takes immediate effect without a Save button (e.g., Auto-sync, Dark UI, Hardware Acceleration).',
      'Bind checked={{flag}} to keep the pill synchronized with application state.',
    ],
    avoidWhen: [
      'Do not use <toggle> inside transactional Save/Cancel forms where changes do not apply immediately — use <checkbox>.',
    ],
    attributes: [
      { name: 'text / title', type: 'string', defaultVal: 'inner text', desc: 'Label rendered beside the pill switch.' },
      { name: 'checked / value', type: 'bool | {{flag}}', defaultVal: 'false', desc: 'Initial or reactive ON/OFF state.' },
      { name: 'onclick / onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires immediately whenever flipped.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'tg.checked / tg.value', returns: 'bool', desc: 'Read or set ON/OFF state (triggers instant repaint).' },
      { member: 'tg.text', returns: 'string', desc: 'Read or change caption beside the switch.' },
    ],
    events: [{ name: 'onclick / onchange', trigger: 'Fires on click or Spacebar toggle.' }],
    keyboard: 'Focusable with Tab (WS_TABSTOP); press Spacebar or click anywhere on the pill/label to flip.',
    exampleLabel: 'toggle-settings.waml',
    exampleCode: `<window title="Settings" width="360">
  <toggle id="tgSync" checked="{{autoSync}}" onchange="autoSync = tgSync.checked">
    Auto-sync in background
  </toggle>
  <label>Sync enabled: {{autoSync}}</label>
</window>

<script>
  state autoSync: bool = true;
</script>`,
  },
  {
    id: 'ctrl-select',
    tag: '<select>',
    name: 'Select / Editable Combobox',
    aliases: ['<dropdown>', '<combo>'],
    family: 'inputs',
    win32Class: 'COMBOBOX (CBS_DROPDOWNLIST; CBS_DROPDOWN when editable)',
    picture: './images/controls/item-select.png',
    pictureAlt: 'Real Windows 11 screenshot of a native dropdown combo box showing Windows x86-64',
    summary:
      'Compact dropdown selector populated via <option> tags or script .add(). Add the editable attribute (CBS_DROPDOWN) when users should also be able to type a custom value.',
    whenToUse: [
      'Use for choosing one value from 4+ options without occupying vertical screen space.',
      'Add editable for address bars, search-with-history, or font-size inputs where users can either pick or type.',
    ],
    avoidWhen: [
      'Do not use <select> when users need to compare all items side-by-side or pick multiple items — use <listbox>.',
    ],
    attributes: [
      { name: 'value', type: 'int | {{state}}', defaultVal: '-1', desc: 'Zero-based selected item index.' },
      { name: 'editable', type: 'bool', defaultVal: 'false', desc: 'Switches from pick-only (CBS_DROPDOWNLIST) to editable combobox (CBS_DROPDOWN).' },
      { name: 'onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires on CBN_SELCHANGE when a dropdown option is picked.' },
      { name: 'oninput', type: 'JS handler', defaultVal: '—', desc: 'Fires on CBN_EDITCHANGE as the user types in an editable <select>.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'cb.index / cb.value', returns: 'int', desc: 'Get or set selected index (0-based, -1 if none).' },
      { member: 'cb.selectedText', returns: 'string', desc: 'Returns selected option text (or typed text when editable).' },
      { member: 'cb.text', returns: 'string', desc: 'Read or write live edit box text on <select editable>.' },
      { member: 'cb.count', returns: 'int', desc: 'Total number of items (CB_GETCOUNT).' },
      { member: 'cb.add(s) / cb.remove(i) / cb.clear()', returns: 'void', desc: 'Mutate dropdown options dynamically.' },
    ],
    events: [
      { name: 'onchange', trigger: 'Fires on CBN_SELCHANGE.' },
      { name: 'oninput', trigger: 'Fires on CBN_EDITCHANGE (editable mode).' },
    ],
    keyboard: 'Alt+Down opens the popup list; Up/Down navigates options; type-ahead matches prefixes.',
    exampleLabel: 'select-editable.waml',
    exampleCode: `<window title="Target Selector" width="380">
  <select id="cb" editable value="0" onchange="showPick()">
    <option>Windows x86-64</option>
    <option>Console CLI</option>
    <option>Windows Service</option>
  </select>
  <label id="out">Selected: Windows x86-64</label>
</window>

<script>
  function showPick() {
    out.text = "Selected: " + cb.selectedText;
  }
</script>`,
  },
  {
    id: 'ctrl-spinner',
    tag: '<spinner>',
    name: 'Numeric Spinner (Up-Down)',
    aliases: ['<spin>', '<input type="number">'],
    family: 'inputs',
    win32Class: 'msctls_updown32 (UDM_SETRANGE32)',
    picture: './images/controls/item-spinner.png',
    pictureAlt: 'Real Windows 11 screenshot of a numeric input with attached native up-down spinner arrows showing 42',
    summary:
      'Native Windows up-down stepper control. Prefer <input type="number" min="1" max="99" value="42" /> to automatically create an ES_NUMBER edit box with an attached spinner buddy, or place <spinner> right after an <input>.',
    whenToUse: [
      'Use for bounded integers where small ±1 increments are common (port numbers, retry counts, age, font size).',
    ],
    avoidWhen: [
      'Do not use for continuous visual adjustments where immediate preview matters — use <slider>.',
    ],
    attributes: [
      { name: 'min / max', type: 'int', defaultVal: '0 / 100', desc: 'Enforced lower and upper integer bounds (UDM_SETRANGE32).' },
      { name: 'value', type: 'int | {{state}}', defaultVal: '0', desc: 'Current numeric value.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'sp.value', returns: 'int', desc: 'Read or set current 32-bit integer position (UDM_GETPOS32 / UDM_SETPOS32).' },
    ],
    events: [],
    keyboard: 'Up and Down arrow keys increment/decrement inside the buddied numeric box.',
    exampleLabel: 'number-spinner.waml',
    exampleCode: `<window title="Server Config" width="320">
  <label>Worker threads (1–32)</label>
  <input id="workers" type="number" min="1" max="32" value="4" />
  <button onclick="info('Threads: ' + workers.value, 'Config')">Apply</button>
</window>`,
  },

  // =========================================================================
  // 3. RANGES, PROGRESS & PICKERS (7 controls)
  // =========================================================================
  {
    id: 'ctrl-progress',
    tag: '<progress>',
    name: 'Progress Bar',
    aliases: ['<bar>'],
    family: 'ranges',
    win32Class: 'msctls_progress32 (PBM_SETRANGE32 / PBS_MARQUEE)',
    picture: './images/controls/item-progress.png',
    pictureAlt: 'Real Windows 11 screenshot of a green native progress bar at 68 percent',
    summary:
      'Communicates determinate task completion across any custom min..max range, or animates continuously via indeterminate (PBS_MARQUEE) when total duration is unknown.',
    whenToUse: [
      'Use determinate value={{pct}} with min/max whenever you know total steps or bytes.',
      'Switch to indeterminate (or pb.indeterminate = true) for network or database waits longer than 1 second with unknown length.',
    ],
    avoidWhen: [
      'Do not use <progress> for user-adjustable values — use <slider>.',
    ],
    attributes: [
      { name: 'min / max', type: 'int', defaultVal: '0 / 100', desc: 'Lower and upper range bounds (PBM_SETRANGE32).' },
      { name: 'value', type: 'int | {{state}}', defaultVal: '0', desc: 'Current filled progress position.' },
      { name: 'indeterminate', type: 'bool', defaultVal: 'false', desc: 'Enables animated marquee mode (PBS_MARQUEE).' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Show or hide the progress bar.' },
    ],
    scriptApi: [
      { member: 'pb.value', returns: 'int', desc: 'Read or set current position (PBM_GETPOS / PBM_SETPOS).' },
      { member: 'pb.indeterminate = bool', returns: 'void', desc: 'Toggle animated marquee mode at runtime.' },
    ],
    events: [],
    keyboard: 'Display-only status indicator; not keyboard focusable.',
    exampleLabel: 'progress-modes.waml',
    exampleCode: `<window title="Download" width="400">
  <label>Progress: {{pct}} / 200</label>
  <progress id="pb" min="0" max="200" value="{{pct}}" />
  <row>
    <button onclick="pct = pct + 25">+25</button>
    <button onclick="pb.indeterminate = true">Indeterminate</button>
  </row>
</window>

<script>
  state pct: int = 50;
</script>`,
  },
  {
    id: 'ctrl-slider',
    tag: '<slider>',
    name: 'Trackbar Slider',
    aliases: ['<range>', '<input type="range">'],
    family: 'ranges',
    win32Class: 'msctls_trackbar32 (TBM_SETRANGEMIN / TBM_SETRANGEMAX)',
    picture: './images/controls/item-slider.png',
    pictureAlt: 'Real Windows 11 screenshot of a native trackbar slider with blue thumb at 72',
    summary:
      'Interactive horizontal trackbar for adjusting a value across a bounded min..max range with live WM_HSCROLL onchange updates (works in both main windows and modal dialogs).',
    whenToUse: [
      'Use for volume, zoom, opacity, or threshold settings where immediate visual feedback beats typing exact numbers.',
      'Pair with a live {{value}} label so the exact current number is always legible.',
    ],
    avoidWhen: [
      'Do not use for huge or exact integer ranges like 1..65535 TCP ports — use <input type="number">.',
    ],
    attributes: [
      { name: 'min / max', type: 'int', defaultVal: '0 / 100', desc: 'Minimum and maximum slider endpoints.' },
      { name: 'value', type: 'int | {{state}}', defaultVal: '0', desc: 'Initial or reactive thumb position.' },
      { name: 'onchange', type: 'JS handler', defaultVal: '—', desc: 'Runs continuously on WM_HSCROLL as the user drags.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'sl.value', returns: 'int', desc: 'Read or set thumb position (TBM_GETPOS / TBM_SETPOS).' },
    ],
    events: [{ name: 'onchange', trigger: 'Fires on WM_HSCROLL (mouse drag or keyboard arrows).' }],
    keyboard: 'Left/Right arrows step by 1; PageUp/PageDown jump by larger increments; Home/End jump to min/max.',
    exampleLabel: 'slider-volume.waml',
    exampleCode: `<window title="Audio Mixer" width="380">
  <label>Master Volume: {{vol}}%</label>
  <slider id="sl" min="0" max="100" value="{{vol}}" onchange="vol = sl.value" />
</window>

<script>
  state vol: int = 70;
</script>`,
  },
  {
    id: 'ctrl-scrollbar',
    tag: '<scrollbar>',
    name: 'Standalone Scrollbar',
    aliases: ['<scroll>'],
    family: 'ranges',
    win32Class: 'SCROLLBAR',
    picture: './images/controls/item-scrollbar.png',
    pictureAlt: 'Real Windows 11 screenshot of a horizontal native Windows scrollbar',
    summary:
      'Standalone horizontal Win32 scrollbar for custom panning or timeline scrubbing (e.g., scrubbing a custom <canvas> viewport).',
    whenToUse: [
      'Use when building a custom <canvas> timeline, waveform scrubber, or virtualized viewport.',
    ],
    avoidWhen: [
      'Do not manually wire a <scrollbar> just to scroll form controls — use <scrollview> instead.',
    ],
    attributes: [
      { name: 'value', type: 'int | {{state}}', defaultVal: '0', desc: 'Scroll thumb position (0–100).' },
      { name: 'onchange', type: 'JS handler', defaultVal: '—', desc: 'Runs on WM_HSCROLL.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'scr.value', returns: 'int', desc: 'Get or set scroll thumb position (GetScrollPos / SetScrollPos).' },
    ],
    events: [{ name: 'onchange', trigger: 'Fires on WM_HSCROLL.' }],
    keyboard: 'Supports arrow keys and PageUp/PageDown when focused.',
    exampleLabel: 'scrollbar-scrub.waml',
    exampleCode: `<window title="Timeline" width="400">
  <label id="pos">Offset: 25</label>
  <scrollbar id="scr" value="25" onchange="pos.text = 'Offset: ' + String(scr.value)" />
</window>`,
  },
  {
    id: 'ctrl-datepicker',
    tag: '<datepicker>',
    name: 'Date & Time Picker',
    aliases: ['<date>', '<input type="date">', '<input type="time">'],
    family: 'ranges',
    win32Class: 'SysDateTimePick32 (DTM_GETSYSTEMTIME / DTM_SETSYSTEMTIME / DTS_TIMEFORMAT)',
    picture: './images/controls/item-datepicker.png',
    pictureAlt: 'Real Windows 11 screenshot of a native date picker showing 12/30/2026 with calendar dropdown button',
    summary:
      'Native Windows date dropdown or time stepper control. Always reads and writes clean ISO 8601 strings ("YYYY-MM-DD" in date mode, "HH:MM:SS" when mode="time" or <input type="time">) regardless of user OS locale.',
    whenToUse: [
      'Use for deadlines, birthdays, log filters, or schedules (mode="time" or <input type="time"> for clock times).',
      'Pass .value directly into SQLite TEXT columns or JSON payloads — it is already ISO 8601.',
    ],
    avoidWhen: [
      'Do not use <datepicker> when the user needs to view a whole month grid at a glance — use <calendar>.',
    ],
    attributes: [
      { name: 'value', type: 'ISO string', defaultVal: 'today / now', desc: '"YYYY-MM-DD" for date mode, "HH:MM:SS" for time mode.' },
      { name: 'mode', type: 'date | time', defaultVal: 'date', desc: 'Set mode="time" (or use <input type="time">) for DTS_TIMEFORMAT.' },
      { name: 'onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires on DTN_DATETIMECHANGE.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'dp.value', returns: 'string', desc: 'Read or set ISO date ("YYYY-MM-DD") or ISO time ("HH:MM:SS").' },
    ],
    events: [{ name: 'onchange', trigger: 'Fires via WM_NOTIFY (DTN_DATETIMECHANGE).' }],
    keyboard: 'Left/Right moves between year/month/day (or hour/min/sec) segments; Up/Down increments; Alt+Down opens calendar popup.',
    exampleLabel: 'date-time-picker.waml',
    exampleCode: `<window title="Schedule" width="380">
  <row>
    <datepicker id="dp" value="2026-12-30" onchange="show()" />
    <input id="tp" type="time" value="14:30:00" onchange="show()" />
  </row>
  <label id="iso">2026-12-30T14:30:00</label>
</window>

<script>
  function show() { iso.text = dp.value + "T" + tp.value; }
</script>`,
  },
  {
    id: 'ctrl-calendar',
    tag: '<calendar>',
    name: 'Month Calendar',
    aliases: ['<cal>'],
    family: 'ranges',
    win32Class: 'SysMonthCal32 (MCM_GETCURSEL / MCM_SETCURSEL)',
    picture: './images/controls/item-calendar.png',
    pictureAlt: 'Real Windows 11 screenshot of a full December 2026 native month calendar grid',
    summary:
      'Always-visible native monthly calendar grid for picking dates visually, backed by real MCM_GETCURSEL / MCM_SETCURSEL ISO "YYYY-MM-DD" strings.',
    whenToUse: [
      'Use in booking screens, planners, or dashboard sidebars where seeing weekdays and month context matters.',
    ],
    avoidWhen: [
      'Avoid in compact forms — use <datepicker> instead.',
    ],
    attributes: [
      { name: 'value', type: 'ISO YYYY-MM-DD', defaultVal: 'today', desc: 'Initially selected date.' },
      { name: 'onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires on MCN_SELCHANGE / MCN_SELECT.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'cal.value', returns: 'string', desc: 'Read or set selected date in ISO "YYYY-MM-DD" format.' },
    ],
    events: [{ name: 'onchange', trigger: 'Fires via WM_NOTIFY (MCN_SELCHANGE).' }],
    keyboard: 'Arrow keys move across days/weeks; PageUp/PageDown switch months.',
    exampleLabel: 'calendar-picker.waml',
    exampleCode: `<window title="Planner" width="320" height="310">
  <calendar id="cal" value="2026-12-30" onchange="lbl.text = 'Picked: ' + cal.value" />
  <label id="lbl">Picked: 2026-12-30</label>
</window>`,
  },
  {
    id: 'ctrl-ip',
    tag: '<ip>',
    name: 'IPv4 Address Input',
    aliases: ['<ipinput>'],
    family: 'ranges',
    win32Class: 'SysIPAddress32 (IPM_GETADDRESS / IPM_SETADDRESS)',
    picture: './images/controls/item-ip.png',
    pictureAlt: 'Real Windows 11 screenshot of a native 4-octet IPv4 box showing 192.168.1.42',
    summary:
      'Structured four-octet IPv4 address field that enforces 0–255 numeric bounds per octet automatically and reads/writes standard dotted-quad strings ("192.168.1.42").',
    whenToUse: [
      'Use in network utilities, firewall tools, router configs, or LAN server settings requiring valid IPv4 addresses.',
    ],
    avoidWhen: [
      'Do not use for hostnames, URLs, or IPv6 addresses — use <input>.',
    ],
    attributes: [
      { name: 'value', type: 'string ("a.b.c.d")', defaultVal: '0.0.0.0', desc: 'Initial IPv4 address.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'ip.value', returns: 'string', desc: 'Get or set dotted IPv4 string ("10.0.0.1").' },
    ],
    events: [],
    keyboard: 'Pressing dot (.) or typing 3 digits advances automatically to the next octet; Left/Right arrows navigate octets.',
    exampleLabel: 'ip-address.waml',
    exampleCode: `<window title="Network" width="320">
  <label>Gateway IPv4</label>
  <ip id="gw" value="192.168.1.1" />
  <button onclick="info('Target: ' + gw.value, 'Network')">Ping</button>
</window>`,
  },
  {
    id: 'ctrl-hotkey',
    tag: '<hotkey>',
    name: 'Hotkey Capture Input',
    aliases: ['<shortcut>'],
    family: 'ranges',
    win32Class: 'msctls_hotkey32 (HKM_GETHOTKEY / HKM_SETHOTKEY)',
    picture: './images/controls/item-hotkey.png',
    pictureAlt: 'Real Windows 11 screenshot of a native Windows hotkey capture field showing None',
    summary:
      'Captures arbitrary keyboard shortcut combinations (Ctrl/Shift/Alt + Virtual Key) directly from user keypresses as a packed Win32 hotkey word.',
    whenToUse: [
      'Use in preferences dialogs so users can customize keyboard shortcuts without typing key names manually.',
    ],
    avoidWhen: [
      'Do not use for fixed menu shortcuts — declare shortcut="Ctrl+S" directly on <item> inside <menu>.',
    ],
    attributes: [
      { name: 'value', type: 'int (packed VK/mod)', defaultVal: '0', desc: 'Initial packed Win32 hotkey word.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'hk.value', returns: 'int', desc: 'Read or set packed hotkey value (low byte = VK, high byte = HOTKEYF_* modifiers).' },
    ],
    events: [],
    keyboard: 'Focus the field and press any modifier + key combination; press Backspace to clear to None.',
    exampleLabel: 'hotkey-capture.waml',
    exampleCode: `<window title="Shortcuts" width="320">
  <label>Quick Launch Shortcut</label>
  <hotkey id="hk" />
  <button onclick="info('Code: ' + String(hk.value), 'Shortcuts')">Save Shortcut</button>
</window>`,
  },

  // =========================================================================
  // 4. COLLECTIONS, TREES & TABLES (5 controls)
  // =========================================================================
  {
    id: 'ctrl-toolbar',
    tag: '<toolbar>',
    name: 'Action Toolbar',
    aliases: [],
    family: 'collections',
    win32Class: 'ToolbarWindow32 (TBSTYLE_FLAT | TBSTYLE_LIST)',
    picture: './images/controls/item-toolbar.png',
    pictureAlt: 'Real Windows 11 screenshot of a top native action toolbar showing New, Open, Save, separator, and Build',
    summary:
      'Top-aligned flat command strip hosting high-frequency actions (<item title="..." onclick="..." />) separated by vertical dividers (<hr />).',
    whenToUse: [
      'Use in editors, viewers, and productivity tools to keep the 4–7 most common commands one click away.',
    ],
    avoidWhen: [
      'Do not cram 20+ items into a single toolbar — put secondary actions in top-level <menu> bars.',
    ],
    attributes: [
      { name: 'child <item>', type: 'title, onclick', defaultVal: '—', desc: 'Adds a flat toolbar button.' },
      { name: 'child <hr />', type: 'separator', defaultVal: '—', desc: 'Adds a vertical divider between action groups.' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Show or hide toolbar.' },
    ],
    scriptApi: [
      { member: 'tb.show() / tb.hide()', returns: 'void', desc: 'Toggle toolbar visibility.' },
    ],
    events: [{ name: '<item onclick>', trigger: 'Fires via WM_COMMAND when the toolbar button is clicked.' }],
    keyboard: 'Supports standard toolbar activation and pairs cleanly with <menu> Ctrl+* accelerators.',
    exampleLabel: 'toolbar-strip.waml',
    exampleCode: `<window title="Editor" width="480" height="260">
  <toolbar x="0" y="0" w="480" h="30">
    <item title="New" onclick="ed.clear()" />
    <item title="Save" onclick="info('Saved', 'Editor')" />
    <hr />
    <item title="Quit" onclick="close()" />
  </toolbar>
  <textarea id="ed" x="12" y="40" w="456" h="200">Ready...</textarea>
</window>`,
  },
  {
    id: 'ctrl-tabs',
    tag: '<tabs>',
    name: 'Tabs & Declarative Tab Panels',
    aliases: ['<tab>'],
    family: 'collections',
    win32Class: 'SysTabControl32 (TCM_GETCURSEL / TCM_SETCURSEL)',
    picture: './images/controls/item-tabs.png',
    pictureAlt: 'Real Windows 11 screenshot of a native tab strip showing Overview, Tasks, and Settings',
    summary:
      'Multi-view navigation strip. Populate simple tab headers with <option>, or nest child controls inside <tab title="...">...</tab> so Waml automatically shows and hides each panel on switch.',
    whenToUse: [
      'Use to divide settings or dashboards into 2–6 sibling views without opening new windows.',
      'Prefer declarative <tab title="..."> panels over manual .show()/.hide() boilerplate.',
    ],
    avoidWhen: [
      'Avoid deeply nested tabs inside tabs — use a left <tree> or <listbox> master-detail layout instead.',
    ],
    attributes: [
      { name: 'value', type: 'int | {{state}}', defaultVal: '0', desc: 'Zero-based active tab index.' },
      { name: 'onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires on TCN_SELCHANGE.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'nav.index / nav.value', returns: 'int', desc: 'Get or set active tab index (auto-syncs declarative <tab> panels).' },
      { member: 'nav.count', returns: 'int', desc: 'Total tab count (TCM_GETITEMCOUNT).' },
      { member: 'nav.add(title) / nav.clear()', returns: 'void', desc: 'Dynamically append or clear tabs.' },
    ],
    events: [{ name: 'onchange', trigger: 'Fires via WM_NOTIFY (TCN_SELCHANGE).' }],
    keyboard: 'Tab focuses the tab strip; Left/Right arrows switch between tabs.',
    exampleLabel: 'tabs-panels.waml',
    exampleCode: `<window title="Preferences" width="420" height="240">
  <tabs id="nav" x="14" y="14" w="392" h="200">
    <tab title="General">
      <checkbox checked="true">Launch at login</checkbox>
    </tab>
    <tab title="Network">
      <input placeholder="Proxy URL..." />
    </tab>
  </tabs>
</window>`,
  },
  {
    id: 'ctrl-listbox',
    tag: '<listbox>',
    name: 'Listbox (Single & Multi-Select)',
    aliases: ['<list>'],
    family: 'collections',
    win32Class: 'LISTBOX (LBS_NOTIFY; + LBS_MULTIPLESEL | LBS_EXTENDEDSEL when multiple)',
    picture: './images/controls/item-listbox.png',
    pictureAlt: 'Real Windows 11 screenshot of a scrollable native listbox with Beta highlighted',
    summary:
      'Vertical scrollable list of selectable items supporting single selection (.index, .selectedText) or multi-selection via multiple (.selectedItems(): int[]) and ondblclick.',
    whenToUse: [
      'Use when users benefit from seeing several items at once without opening a dropdown.',
      'Add multiple when users should Ctrl+Click or Shift+Click multiple items for batch actions.',
    ],
    avoidWhen: [
      'Do not use <listbox> for multi-column records with headers — use <table>.',
    ],
    attributes: [
      { name: 'value', type: 'int | {{state}}', defaultVal: '-1', desc: 'Initially selected item index.' },
      { name: 'multiple', type: 'bool', defaultVal: 'false', desc: 'Enables Ctrl/Shift multi-selection (LBS_MULTIPLESEL | LBS_EXTENDEDSEL).' },
      { name: 'onchange / ondblclick', type: 'JS handler', defaultVal: '—', desc: 'Fires on LBN_SELCHANGE / LBN_DBLCLK.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'lb.index / lb.value', returns: 'int', desc: 'Selected index in single-select mode (-1 if none).' },
      { member: 'lb.selectedText', returns: 'string', desc: 'UTF-8 text of the currently selected item.' },
      { member: 'lb.selectedItems()', returns: 'int[]', desc: 'Returns array of all selected indices when multiple is enabled.' },
      { member: 'lb.count', returns: 'int', desc: 'Total item count (LB_GETCOUNT).' },
      { member: 'lb.add(s) / lb.remove(i) / lb.clear()', returns: 'void', desc: 'Add, delete, or clear items.' },
    ],
    events: [
      { name: 'onchange', trigger: 'Fires on LBN_SELCHANGE.' },
      { name: 'ondblclick', trigger: 'Fires on LBN_DBLCLK.' },
    ],
    keyboard: 'Up/Down arrows navigate; Shift+Arrow or Ctrl+Click selects ranges when multiple is set.',
    exampleLabel: 'listbox-select.waml',
    exampleCode: `<window title="Environments" width="340" height="220">
  <listbox id="lb" value="0" onchange="pick()" ondblclick="openEnv()">
    <option>Development</option>
    <option>Staging</option>
    <option>Production</option>
  </listbox>
  <label id="lbl">Active: Development</label>
</window>

<script>
  function pick() { lbl.text = "Active: " + lb.selectedText; }
  function openEnv() { info("Opening " + lb.selectedText, "Environments"); }
</script>`,
  },
  {
    id: 'ctrl-tree',
    tag: '<tree>',
    name: 'Hierarchical Tree View',
    aliases: ['<treeview>'],
    family: 'collections',
    win32Class: 'SysTreeView32 (TVS_HASLINES | TVS_HASBUTTONS | TVS_LINESATROOT)',
    picture: './images/controls/item-tree.png',
    pictureAlt: 'Real Windows 11 screenshot of an expanded native tree view showing waml-app, src, main.waml, and db.waml',
    summary:
      'Expandable parent-child hierarchy with native connecting lines and collapse buttons. Build nested trees with .add() -> HTREEITEM, .addChild(parent, text), .expand(item), and read the focused node via .selected.',
    whenToUse: [
      'Use for folder explorers, registry browsers, JSON/XML inspectors, or categorized navigation sidebars.',
    ],
    avoidWhen: [
      'Do not use <tree> for flat lists without hierarchy — use <listbox> or <table>.',
    ],
    attributes: [
      { name: 'onchange / ondblclick', type: 'JS handler', defaultVal: '—', desc: 'Fires on TVN_SELCHANGEDW / NM_DBLCLK.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'tr.add(text)', returns: 'int (HTREEITEM)', desc: 'Inserts a root node and returns its handle.' },
      { member: 'tr.addChild(parent, text)', returns: 'int (HTREEITEM)', desc: 'Inserts a nested child node under parent.' },
      { member: 'tr.expand(item)', returns: 'void', desc: 'Expands a parent node (TVM_EXPAND).' },
      { member: 'tr.selected / tr.value', returns: 'string', desc: 'Returns UTF-8 text of the currently selected node.' },
      { member: 'tr.count / tr.clear()', returns: 'int / void', desc: 'Total node count (TVM_GETCOUNT) or clear all nodes.' },
    ],
    events: [
      { name: 'onchange', trigger: 'Fires on TVN_SELCHANGEDW.' },
      { name: 'ondblclick', trigger: 'Fires on NM_DBLCLK.' },
    ],
    keyboard: 'Up/Down move across visible nodes; Right expands or enters children; Left collapses or jumps to parent.',
    exampleLabel: 'tree-explorer.waml',
    exampleCode: `<window title="Project Tree" width="340" height="240" onload="populate()">
  <tree id="tr" h="160" onchange="lbl.text = 'Node: ' + tr.selected" />
  <label id="lbl">Node: (none)</label>
</window>

<script>
  function populate() {
    let root: int = tr.add("my-app");
    tr.addChild(root, "main.waml");
    tr.addChild(root, "utils.waml");
    tr.expand(root);
  }
</script>`,
  },
  {
    id: 'ctrl-table',
    tag: '<table>',
    name: 'Multi-Column Data Table',
    aliases: ['<listview>', '<grid>'],
    family: 'collections',
    win32Class: 'SysListView32 (LVS_REPORT | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES; + LVS_EX_CHECKBOXES)',
    picture: './images/controls/item-table.png',
    pictureAlt: 'Real Windows 11 screenshot of a multi-column native table with row checkboxes and gridlines',
    summary:
      'Report-mode native Windows table supporting HTML <thead>/<th>/<tr>/<td> markup or columns="A,B,C", full-row selection, optional row checkboxes, and dynamic cell read/write.',
    whenToUse: [
      'Use for structured multi-column records: SQLite query results, file lists, tasks, logs, or invoices.',
      'Add checkboxes to let users tick multiple rows for batch delete, export, or install.',
    ],
    avoidWhen: [
      'Avoid <table> for single-column pick lists — <listbox> is lighter and simpler.',
    ],
    attributes: [
      { name: 'columns', type: 'CSV string', defaultVal: '"Items"', desc: 'Comma-separated column headers (or use <thead><tr><th>...</th></tr></thead>).' },
      { name: 'checkboxes', type: 'bool', defaultVal: 'false', desc: 'Adds native row checkboxes (LVS_EX_CHECKBOXES).' },
      { name: 'onchange / ondblclick', type: 'JS handler', defaultVal: '—', desc: 'Fires on LVN_ITEMCHANGED / NM_DBLCLK.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'tbl.addColumn(title[, width])', returns: 'void', desc: 'Appends a column dynamically.' },
      { member: 'tbl.addRow(array)', returns: 'int', desc: 'Appends a row from an array of cell strings.' },
      { member: 'tbl.getCell(row, col) / tbl.setCell(r, c, txt)', returns: 'string / void', desc: 'Reads or updates an individual cell.' },
      { member: 'tbl.isChecked(row) / tbl.setChecked(row, bool)', returns: 'bool / void', desc: 'Gets or sets checkbox state when checkboxes is enabled.' },
      { member: 'tbl.index / tbl.rowCount / tbl.count / tbl.clear()', returns: 'int / void', desc: 'Selected row index, total row count, or clear all rows.' },
    ],
    events: [
      { name: 'onchange', trigger: 'Fires on LVN_ITEMCHANGED.' },
      { name: 'ondblclick', trigger: 'Fires on NM_DBLCLK.' },
    ],
    keyboard: 'Up/Down navigate rows; Space toggles the row checkbox when checkboxes is enabled; columns resize via header dividers.',
    exampleLabel: 'table-checkboxes.waml',
    exampleCode: `<window title="Tasks" width="440" height="240" onload="init()">
  <table id="tbl" h="150" columns="Task,Owner,Status" checkboxes>
    <tr><td>Build release</td><td>Ada</td><td>Ready</td></tr>
    <tr><td>Sign binary</td><td>Nader</td><td>Pending</td></tr>
  </table>
  <button onclick="report()">Check Row 0</button>
</window>

<script>
  function init() { tbl.setChecked(0, true); }
  function report() {
    info(tbl.getCell(0, 0) + " checked=" + String(tbl.isChecked(0)), "Tasks");
  }
</script>`,
  },

  // =========================================================================
  // 5. CONTAINERS, LAYOUT & DROPZONE (7 controls)
  // =========================================================================
  {
    id: 'ctrl-panel',
    tag: '<panel>',
    name: 'Styled Surface Panel / Card',
    aliases: ['<card>'],
    family: 'containers',
    win32Class: 'WamlPanelClass (WM_PAINT + transparent WM_CTLCOLORSTATIC)',
    picture: './images/controls/item-panel.png',
    pictureAlt: 'Real Windows 11 screenshot of a soft blue bordered panel card showing Binary Footprint 25.6 KB',
    summary:
      'Native child container that paints a custom solid background (bg="#RRGGBB") and optional 1px border while automatically rendering nested <label> children transparently over its surface in both Light and Dark Mode.',
    whenToUse: [
      'Use for KPI stat cards, callout banners, inspector sidebars, or visual grouping sections.',
    ],
    avoidWhen: [
      'Do not use <panel> when a classic titled outline frame is clearer — use <group title="...">.',
    ],
    attributes: [
      { name: 'bg', type: '#RRGGBB', defaultVal: 'surface auto', desc: 'Custom card background color.' },
      { name: 'border', type: 'bool', defaultVal: 'false', desc: 'Draws a crisp 1px theme-aware outline around the panel.' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Show or hide the panel and all nested children.' },
    ],
    scriptApi: [
      { member: 'pn.show() / pn.hide()', returns: 'void', desc: 'Toggle visibility of the panel and its children.' },
    ],
    events: [],
    keyboard: 'Forwards child WM_COMMAND, WM_NOTIFY, and WM_HSCROLL seamlessly to the parent window.',
    exampleLabel: 'panel-kpi.waml',
    exampleCode: `<window title="Metrics" width="300" height="160">
  <panel x="20" y="20" w="260" h="110" bg="#EEF4FF" border>
    <label x="16" y="14" color="#1E40AF" bold>BINARY SIZE</label>
    <h1 x="16" y="38" color="#1E3A8A">25.6 KB</h1>
    <label x="16" y="76" color="#3B82F6">Zero external DLLs</label>
  </panel>
</window>`,
  },
  {
    id: 'ctrl-group',
    tag: '<group>',
    name: 'Group Box Frame',
    aliases: ['<fieldset>', '<box>'],
    family: 'containers',
    win32Class: 'BUTTON (BS_GROUPBOX)',
    picture: './images/controls/item-group.png',
    pictureAlt: 'Real Windows 11 screenshot of a native titled group box labeled Connection Settings',
    summary:
      'Classic Windows titled group outline used to visually cluster related form controls under a concise section title.',
    whenToUse: [
      'Use to separate distinct sections of a settings window or modal dialog (e.g., Connection Settings, Preferences).',
    ],
    avoidWhen: [
      'Avoid nesting group boxes inside group boxes — use <tabs> or <hr> dividers instead.',
    ],
    attributes: [
      { name: 'title / text', type: 'string', defaultVal: '""', desc: 'Legend text embedded in the top border.' },
      { name: 'bold / size / color', type: 'style', defaultVal: 'default', desc: 'Optional custom legend styling.' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Show or hide frame.' },
    ],
    scriptApi: [
      { member: 'grp.text', returns: 'string', desc: 'Read or update group box legend title.' },
    ],
    events: [],
    keyboard: 'Visual grouping frame; skipped during Tab navigation.',
    exampleLabel: 'group-frame.waml',
    exampleCode: `<window title="Settings" width="340" height="160">
  <group x="16" y="14" w="308" h="120" title="Connection">
    <label x="30" y="42">Host</label>
    <input x="90" y="39" w="214" value="127.0.0.1" />
    <checkbox x="30" y="76" checked="true">Use TLS 1.3</checkbox>
  </group>
</window>`,
  },
  {
    id: 'ctrl-hr',
    tag: '<hr>',
    name: 'Horizontal Rule / Divider',
    aliases: ['<divider>', '<sep>'],
    family: 'containers',
    win32Class: 'STATIC (SS_ETCHEDHORZ)',
    picture: './images/controls/item-hr.png',
    pictureAlt: 'Real Windows 11 screenshot of a crisp native horizontal etched divider line',
    summary:
      'Subtle etched horizontal rule for separating sections, form content from footer action buttons, or items inside <menu> and <toolbar>.',
    whenToUse: [
      'Use between form content and footer Save/Cancel buttons, or between menu/toolbar item groups.',
    ],
    avoidWhen: [
      'Do not draw boxes out of multiple <hr> lines — use <panel border> or <group>.',
    ],
    attributes: [
      { name: 'x / y / w / h / anchor', type: 'layout', defaultVal: 'auto width, 2px high', desc: 'Optional geometry and resize anchoring.' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Show or hide divider.' },
    ],
    scriptApi: [
      { member: 'sep.show() / sep.hide()', returns: 'void', desc: 'Toggle visibility.' },
    ],
    events: [],
    keyboard: 'Decorative separator; skipped during Tab navigation.',
    exampleLabel: 'divider-footer.waml',
    exampleCode: `<window title="Confirm" width="340">
  <label>Delete 3 temporary build artifacts?</label>
  <hr />
  <row>
    <button onclick="close()">Delete</button>
    <button onclick="close()">Cancel</button>
  </row>
</window>`,
  },
  {
    id: 'ctrl-scrollview',
    tag: '<scrollview>',
    name: 'Scrollable Viewport',
    aliases: ['<div scrollable>'],
    family: 'containers',
    win32Class: 'WamlScrollClass (ScrollWindowEx + WM_VSCROLL + WM_MOUSEWHEEL)',
    picture: './images/controls/item-scrollview.png',
    pictureAlt: 'Real Windows 11 screenshot of a native scrollable viewport with vertical scrollbar and nested rows',
    summary:
      'Bounded native child viewport that automatically computes content overflow height, attaches a vertical scrollbar, and scrolls nested child controls via mouse wheel or scrollbar thumb.',
    whenToUse: [
      'Use for long settings forms or checklists taller than the window height.',
    ],
    avoidWhen: [
      'Do not wrap a <textarea>, <listbox>, <tree>, or <table> inside <scrollview> — those controls already have built-in native scrolling.',
    ],
    attributes: [
      { name: 'scrollable', type: 'bool', defaultVal: 'true on <scrollview>', desc: 'Required when using <div scrollable> alias.' },
      { name: 'anchor / flex', type: 'layout', defaultVal: '—', desc: 'Reflows viewport on resizable windows.' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Show or hide viewport.' },
    ],
    scriptApi: [
      { member: 'sv.show() / sv.hide()', returns: 'void', desc: 'Toggle viewport visibility.' },
    ],
    events: [],
    keyboard: 'Supports mouse wheel (WM_MOUSEWHEEL) and scrollbar arrow/page scrolling while forwarding child events to the window.',
    exampleLabel: 'scrollview-form.waml',
    exampleCode: `<window title="Long Form" width="400" height="220">
  <scrollview x="16" y="16" w="368" h="170" scrollable>
    <label>Field 1</label><input placeholder="Value 1" />
    <label>Field 2</label><input placeholder="Value 2" />
    <label>Field 3</label><input placeholder="Value 3" />
    <label>Field 4</label><input placeholder="Value 4" />
  </scrollview>
</window>`,
  },
  {
    id: 'ctrl-splitter',
    tag: '<splitter>',
    name: 'Two-Pane Resizable Splitter',
    aliases: ['<split>', '<pane>'],
    family: 'containers',
    win32Class: 'WamlSplitClass (live 6px drag divider + WM_PAINT + WM_SIZE)',
    picture: './images/controls/item-splitter.png',
    pictureAlt: 'Real Windows 11 screenshot of a two-pane resizable splitter with a 6px vertical divider bar',
    summary:
      'Divides an area into two side-by-side <pane> children separated by a draggable 6px native divider bar. Supports live mouse dragging, window resize refitting (WM_SIZE), and programmatic sp.value = px.',
    whenToUse: [
      'Use for master-detail layouts: <tree> on the left + <textarea>/<richedit> on the right, or request/response panes.',
    ],
    avoidWhen: [
      'Avoid splitters in narrow dialogs (<400px wide) where panes become cramped.',
    ],
    attributes: [
      { name: 'split / value', type: 'int (logical px) | {{state}}', defaultVal: '180', desc: 'Initial or programmatic left pane width in logical pixels.' },
      { name: 'anchor / flex', type: 'layout', defaultVal: '—', desc: 'Use anchor="fill" on resizable windows so both panes refit automatically.' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Show or hide splitter.' },
    ],
    scriptApi: [
      { member: 'sp.value', returns: 'int', desc: 'Read divider position or assign sp.value = 240 to reposition panes immediately.' },
    ],
    events: [],
    keyboard: 'Hovering over the 6px bar displays IDC_SIZEWE; drag to resize with safe 48px minimum clamping.',
    exampleLabel: 'splitter-ide.waml',
    exampleCode: `<window title="Inspector" width="560" height="320" resizable="true">
  <splitter id="sp" x="12" y="12" w="536" h="280" split="200" anchor="fill">
    <pane><listbox><option>main.waml</option><option>db.waml</option></listbox></pane>
    <pane><textarea value="Select a file to inspect..." /></pane>
  </splitter>
</window>`,
  },
  {
    id: 'ctrl-dropzone',
    tag: '<dropzone>',
    name: 'File Drag-and-Drop Zone',
    aliases: [],
    family: 'containers',
    win32Class: 'WamlDropClass (DragAcceptFiles + WM_DROPFILES)',
    picture: './images/controls/item-dropzone.png',
    pictureAlt: 'Real Windows 11 screenshot of a dashed blue rounded dropzone reading Drop a file here (WM_DROPFILES)',
    summary:
      'Dedicated native drag-and-drop target card painted with a dashed accent border and centered prompt. Dropping any file from Windows Explorer populates event.file and triggers ondrop.',
    whenToUse: [
      'Use in file converters, hashers (crypto.sha256), log analyzers, or image viewers so users can drop files without opening a modal picker.',
    ],
    avoidWhen: [
      'Note: Windows UIPI blocks drag-and-drop from non-elevated Explorer into uac="admin" processes.',
    ],
    attributes: [
      { name: 'text / title', type: 'string', defaultVal: 'inner text', desc: 'Centered instructional text inside the dashed target.' },
      { name: 'ondrop', type: 'JS handler', defaultVal: '—', desc: 'Runs when a file is dropped; read path via event.file.' },
      { name: 'disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / true', desc: 'Availability and visibility.' },
    ],
    scriptApi: [
      { member: 'dz.text', returns: 'string', desc: 'Update the prompt text inside the drop target.' },
      { member: 'event.file', returns: 'string', desc: 'Full UTF-8 path of the dropped file inside ondrop.' },
    ],
    events: [{ name: 'ondrop', trigger: 'Fires on WM_DROPFILES with event.file populated.' }],
    keyboard: 'Pair with a Browse <button onclick="openFile(...)"> alongside <dropzone> for keyboard-only users.',
    exampleLabel: 'dropzone-hasher.waml',
    exampleCode: `<window title="SHA-256 Hasher" width="420" height="220">
  <dropzone id="dz" h="100" ondrop="hashDropped()">Drop any file here to hash</dropzone>
  <label id="out">Waiting for file...</label>
</window>

<script>
  import { sha256 } from std.crypto;
  function hashDropped() {
    let data: string = readFile(event.file);
    out.text = "SHA-256: " + sha256(data).slice(0, 16) + "...";
  }
</script>`,
  },
  {
    id: 'ctrl-statusbar',
    tag: '<statusbar>',
    name: 'Multi-Part Status Bar',
    aliases: ['<status>'],
    family: 'containers',
    win32Class: 'msctls_statusbar32 (SB_SETPARTS / SB_SETTEXTW)',
    picture: './images/controls/item-statusbar.png',
    pictureAlt: 'Real Windows 11 screenshot of a bottom-docked 3-pane statusbar showing Ready, UTF-8, and Ln 1, Col 1',
    summary:
      'Auto-docked bottom strip displaying live system status. Supports single-text mode (sb.text = "...") or multi-part DPI-scaled panes via parts="180,140,-1" and sb.setPart(idx, text).',
    whenToUse: [
      'Use to surface non-blocking status feedback: row counts, encoding, cursor position, or active theme.',
    ],
    avoidWhen: [
      'Do not place coordinates (x/y/w/h) on <statusbar> — it docks automatically to the bottom of <window> (E0207 otherwise).',
    ],
    attributes: [
      { name: 'text', type: 'string | {{state}}', defaultVal: '""', desc: 'Single-pane caption text.' },
      { name: 'parts', type: 'CSV widths ("180,140,-1")', defaultVal: 'single pane', desc: 'Logical pixel widths for each pane (-1 stretches the last pane to the right edge).' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Show or hide the status bar.' },
    ],
    scriptApi: [
      { member: 'sb.text', returns: 'string', desc: 'Read or set pane 0 text.' },
      { member: 'sb.setPart(idx, text)', returns: 'void', desc: 'Update a specific pane (0..15) via SB_SETTEXTW.' },
      { member: 'sb.setParts(csv)', returns: 'void', desc: 'Reconfigure pane widths dynamically via SB_SETPARTS.' },
    ],
    events: [],
    keyboard: 'Passive status region; automatically repositions on WM_SIZE and WM_DPICHANGED.',
    exampleLabel: 'statusbar-parts.waml',
    exampleCode: `<window title="Notes" width="460" height="220" onload="init()">
  <textarea id="ed" h="140">Hello multi-part statusbar</textarea>
  <statusbar id="sb" parts="180,120,-1" />
</window>

<script>
  function init() {
    sb.setPart(0, "Ready");
    sb.setPart(1, "UTF-8");
    sb.setPart(2, "Windows PE64");
  }
</script>`,
  },

  // =========================================================================
  // 6. GRAPHICS, MEDIA & RICH TEXT (3 controls)
  // =========================================================================
  {
    id: 'ctrl-img',
    tag: '<img>',
    name: 'Image Viewer (Disk & Embedded)',
    aliases: ['<image>'],
    family: 'graphics',
    win32Class: 'WamlGfxClass (gdiplus.dll GdipLoadImageFromFile / GdipLoadImageFromStream)',
    picture: './images/controls/item-img.png',
    pictureAlt: 'Real Windows 11 screenshot of a crisp embedded blue W emblem rendered inside an img control',
    summary:
      'Renders PNG, JPEG, or BMP images via GDI+. Prefix the path with embed: (e.g., src="embed:logo.png") to bundle raw image bytes inside your standalone .exe’s .rsrc section at compile time.',
    whenToUse: [
      'Use embed: for app logos, empty-state illustrations, or badges so your .exe ships as one self-contained file.',
      'Use plain disk paths for runtime photo previews (pic.src = openFile()).',
    ],
    avoidWhen: [
      'Avoid loading huge unresized images repeatedly inside tight timers; decode once or draw onto <canvas>.',
    ],
    attributes: [
      { name: 'src', type: 'path | "embed:path"', defaultVal: '""', desc: 'Disk path or compile-time embedded resource (missing embed: fails with E0403).' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Show or hide image.' },
    ],
    scriptApi: [
      { member: 'pic.src = path', returns: 'void', desc: 'Swap the displayed image dynamically from disk or embed:.' },
    ],
    events: [],
    keyboard: 'Non-interactive visual media element.',
    exampleLabel: 'img-embed.waml',
    exampleCode: `<window title="About" width="360" height="160">
  <row>
    <img id="logo" src="embed:logo.png" w="64" h="64" />
    <col>
      <h2>Waml Studio</h2>
      <label>Single-EXE embedded asset</label>
    </col>
  </row>
</window>`,
  },
  {
    id: 'ctrl-canvas',
    tag: '<canvas>',
    name: 'Double-Buffered 2D Canvas',
    aliases: [],
    family: 'graphics',
    win32Class: 'WamlGfxClass (CreateCompatibleDC + BitBlt)',
    picture: './images/controls/item-canvas.png',
    pictureAlt: 'Real Windows 11 screenshot of a dark double-buffered 2D canvas showing colored bars and a pink circle',
    summary:
      'Off-screen double-buffered 2D drawing surface that blits atomically on WM_PAINT with zero flicker. Supports rectangles, lines, circles, ClearType text, and embedded/disk images.',
    whenToUse: [
      'Use for bar/line charts, sparklines, status gauges, diagrams, or custom visual previews.',
    ],
    avoidWhen: [
      'Do not recreate standard buttons or forms on <canvas> — native Win32 controls give you accessibility, Dark Mode, and Tab focus for free.',
    ],
    attributes: [
      { name: 'x / y / w / h / anchor', type: 'layout', defaultVal: 'auto', desc: 'Canvas bounding rectangle.' },
      { name: 'visible', type: 'bool | {{flag}}', defaultVal: 'true', desc: 'Show or hide canvas.' },
    ],
    scriptApi: [
      { member: 'cv.clear([rgb])', returns: 'void', desc: 'Fills back-buffer with 0xRRGGBB color (default black).' },
      { member: 'cv.fillRect(x, y, w, h, rgb) / cv.drawRect(...)', returns: 'void', desc: 'Draws filled or 1px outlined rectangle.' },
      { member: 'cv.drawLine(x1, y1, x2, y2, rgb)', returns: 'void', desc: 'Draws a line segment.' },
      { member: 'cv.fillCircle(cx, cy, r, rgb)', returns: 'void', desc: 'Draws a filled circle.' },
      { member: 'cv.drawText(x, y, text, rgb)', returns: 'void', desc: 'Renders ClearType UTF-16LE text.' },
      { member: 'cv.drawImage(x, y, w, h, pathOrEmbed)', returns: 'void', desc: 'Draws a scaled PNG/JPEG/BMP image.' },
    ],
    events: [],
    keyboard: 'Drawing surface; pair with <button>, <slider>, or <timer> to trigger redraws.',
    exampleLabel: 'canvas-chart.waml',
    exampleCode: `<window title="Chart" width="320" height="220" onload="draw()">
  <canvas id="cv" x="16" y="16" w="288" h="160" />
</window>

<script>
  function draw() {
    cv.clear(0x161922);
    cv.drawText(14, 12, "Build Metrics", 0xF8FAFC);
    cv.fillRect(20, 50, 40, 90, 0x3B82F6);
    cv.fillRect(76, 75, 40, 65, 0x10B981);
    cv.fillCircle(220, 72, 26, 0xF59E0B);
  }
</script>`,
  },
  {
    id: 'ctrl-richedit',
    tag: '<richedit>',
    name: 'Rich Text & Colored Log Viewer',
    aliases: ['<codeedit>'],
    family: 'graphics',
    win32Class: 'RICHEDIT50W (msftedit.dll)',
    picture: './images/controls/item-richedit.png',
    pictureAlt: 'Real Windows 11 screenshot of a native richedit box with blue INFO, green OK, and amber WARN lines',
    summary:
      'Native Windows RichEdit 5.0 editor (lazily loading msftedit.dll only when used) with .append(text, 0xRRGGBB) for color-coded build logs, terminal output, and syntax-highlighted viewers.',
    whenToUse: [
      'Use for build consoles, HTTP response inspectors, SQL logs, or code editors where color-coded lines improve scanning.',
    ],
    avoidWhen: [
      'For plain uncolored text editing, <textarea> is slightly lighter because it requires no msftedit.dll load.',
    ],
    attributes: [
      { name: 'value / text', type: 'string | {{state}}', defaultVal: 'inner text', desc: 'Initial plain text.' },
      { name: 'readonly / disabled / visible', type: 'bool | {{flag}}', defaultVal: 'false / false / true', desc: 'Read-only log mode or editable mode.' },
      { name: 'bold / size / color', type: 'style', defaultVal: '9pt Segoe UI', desc: 'Base font settings.' },
      { name: 'oninput / onchange', type: 'JS handler', defaultVal: '—', desc: 'Fires on EN_CHANGE.' },
    ],
    scriptApi: [
      { member: 're.append(text[, 0xRRGGBB])', returns: 'void', desc: 'Appends colored UTF-16LE text and auto-scrolls to the end.' },
      { member: 're.value / re.text / re.clear()', returns: 'string / void', desc: 'Read, replace, or clear contents.' },
    ],
    events: [{ name: 'oninput / onchange', trigger: 'Fires on EN_CHANGE.' }],
    keyboard: 'Full RichEdit selection, undo/redo (Ctrl+Z/Y), clipboard, and mouse-wheel scrolling.',
    exampleLabel: 'richedit-console.waml',
    exampleCode: `<window title="Build Output" width="460" height="240" onload="logDemo()">
  <richedit id="out" h="170" readonly />
</window>

<script>
  function logDemo() {
    out.append("[INFO] Compiling app.waml...\r\n", 0x0D6EFD);
    out.append("[OK]   Built app.exe (26 KB)\r\n", 0x198754);
    out.append("[WARN] Unused variable 'tmp'\r\n", 0xD97706);
  }
</script>`,
  },
];
