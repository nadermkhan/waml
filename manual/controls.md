# Waml Native Controls Reference (All 35 Components)

Every Waml UI tag compiles directly to a native Win32 or Common Controls v6 window (`CreateWindowExW`, UTF-16LE, Per-Monitor DPI Awareness v2) with compile-time attribute checking (`E0207`).

Each component below is documented individually with its **real Windows 11 screenshot**, its family **hand-drawn anatomy diagram**, **When to use / Avoid when** guidelines, a runnable `.waml` example, compile-time checked **Attributes**, **Script API**, **Events**, and **Keyboard, DPI & Theme** behavior.

## Component Index

- **Actions & Typography** (5): [`<label>`](#ctrl-label) · [`<button>`](#ctrl-button) · [`<commandlink>`](#ctrl-commandlink) · [`<splitbutton>`](#ctrl-splitbutton) · [`<a>`](#ctrl-link)
- **Form Inputs & Selection** (8): [`<input>`](#ctrl-input) · [`<password>`](#ctrl-password) · [`<textarea>`](#ctrl-textarea) · [`<checkbox>`](#ctrl-checkbox) · [`<radio>`](#ctrl-radio) · [`<toggle>`](#ctrl-toggle) · [`<select>`](#ctrl-select) · [`<spinner>`](#ctrl-spinner)
- **Ranges, Progress & Pickers** (7): [`<progress>`](#ctrl-progress) · [`<slider>`](#ctrl-slider) · [`<scrollbar>`](#ctrl-scrollbar) · [`<datepicker>`](#ctrl-datepicker) · [`<calendar>`](#ctrl-calendar) · [`<ip>`](#ctrl-ip) · [`<hotkey>`](#ctrl-hotkey)
- **Collections, Trees & Tables** (5): [`<toolbar>`](#ctrl-toolbar) · [`<tabs>`](#ctrl-tabs) · [`<listbox>`](#ctrl-listbox) · [`<tree>`](#ctrl-tree) · [`<table>`](#ctrl-table)
- **Containers, Layout & Dropzone** (7): [`<panel>`](#ctrl-panel) · [`<group>`](#ctrl-group) · [`<hr>`](#ctrl-hr) · [`<scrollview>`](#ctrl-scrollview) · [`<splitter>`](#ctrl-splitter) · [`<dropzone>`](#ctrl-dropzone) · [`<statusbar>`](#ctrl-statusbar)
- **Graphics, Media & Rich Text** (3): [`<img>`](#ctrl-img) · [`<canvas>`](#ctrl-canvas) · [`<richedit>`](#ctrl-richedit)

---

## Actions & Typography

Headings, labels, push buttons, UAC shield triggers, Vista+ command links, split buttons, and native hyperlinks.

![Hand-drawn anatomy doodle explaining h1-h3 heading hierarchy, push buttons with UAC shield cue, command link title and note structure, split button primary and menu zones, and hyperlink.](../docs/public/images/doodles/doodle-actions.jpg)

*Anatomy & visual hierarchy of typography, buttons, command links, split buttons, and links.*

<a id="ctrl-label"></a>
### Label & Headings (`<label>`)

**Win32 Class:** `STATIC (SS_LEFT / SS_CENTER / SS_RIGHT)` · **Aliases:** `<h1>`, `<h2>`, `<h3>`, `<p>`, `<span>`, `<lbl>`

Displays static text, form field captions, or typographic headings. Semantic tags `<h1>` (18pt bold), `<h2>` (14pt bold), and `<h3>` (12pt bold) automatically scale across monitor DPI changes.

![Real Windows 11 screenshot of a bold blue Waml heading/label control](../docs/public/images/controls/item-label.png)

**When to use**
- Use `<h1>`–`<h3>` to establish clear visual hierarchy at the top of windows, dialogs, and panels.
- Pair `<label>` with form controls or bind reactive {{state}} templates for live status readouts.
- Use color="#RRGGBB" and bold sparingly to highlight secondary metadata or KPI metrics.

**Avoid when**
- Do not use `<label>` for clickable actions — use `<button>` or `<a>` so keyboard users can Tab to it.
- Do not use `<label>` for multi-line selectable or copyable text — use `<textarea readonly>` instead.

**Example — headings-and-labels.waml**

```html
<window title="Typography" width="420">
  <h1>Account Overview</h1>
  <label color="#555555">Signed in as {{user}}</label>
  <h2 bold color="#1E40AF">Active Plan</h2>
  <label id="status">Status: Healthy</label>
</window>

<script>
  state user: string = "Ada Lovelace";
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `text / title / label` | `string \| {{state}}` | `inner text` | Displayed text or reactive mustache template. |
| `bold` | `bool` | `false (true on h1–h3)` | Renders text in Segoe UI Bold (FW_BOLD). |
| `size` | `int (pt)` | `9 (18/14/12 on h1–h3)` | Font point size, automatically scaled per monitor DPI. |
| `color` | `#RRGGBB` | `theme text` | Custom foreground text color (also works transparently inside `<panel>`). |
| `align` | `left \| center \| right` | `left` | Horizontal text alignment. |
| `visible` | `bool \| {{flag}}` | `true` | Initial or reactive visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `lbl.text / lbl.value` | `string` | Read or update the displayed label text. |
| `lbl.show() / lbl.hide()` | `void` | Show or hide the control dynamically. |

**Keyboard, DPI & Theme:** Non-focusable static text; skipped during Tab navigation. Custom fonts recreate automatically on WM_DPICHANGED.

---

<a id="ctrl-button"></a>
### Push Button (`<button>`)

**Win32 Class:** `BUTTON (BS_PUSHBUTTON)` · **Aliases:** `<btn>`, `<input type="button">`

Triggers an immediate command or submits a form. Supports native Windows UAC shield elevation badges (shield), reactive disabled={{flag}} state, and custom typography.

![Real Windows 11 screenshot of a native Waml push button with Windows UAC shield badge](../docs/public/images/controls/item-button.png)

**When to use**
- Use for primary and secondary actions such as Save, Cancel, Run, or Apply.
- Add shield whenever clicking the button will trigger uac.elevate() or an admin operation.
- Disable actions during background work using disabled={{busy}}.

**Avoid when**
- Avoid using plain `<button>` when an action needs a detailed subtitle explanation — use `<commandlink>`.
- Avoid stacking 5+ buttons in a row for export formats — use `<splitbutton>` or `<toolbar>`.

**Example — button-uac.waml**

```html
<window title="Actions" width="380">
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
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `text / title / label` | `string \| {{state}}` | `inner text` | Button caption. |
| `shield` | `bool` | `false` | Displays the native Windows UAC shield icon (BCM_SETSHIELD). |
| `disabled` | `bool \| {{flag}}` | `false` | Prevents clicks and dims the button. |
| `onclick` | `JS expression / call` | `—` | Handler executed on click or keyboard activation. |
| `bold / size / color` | `style` | `default` | Custom font weight, point size, or text color. |
| `visible` | `bool \| {{flag}}` | `true` | Controls visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `btn.text` | `string` | Get or set the button label. |
| `btn.enable() / btn.disable()` | `void` | Enable or disable interaction. |
| `btn.focus() / btn.show() / btn.hide()` | `void` | Manage keyboard focus and visibility. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onclick` | Fires on BN_CLICKED (mouse click, Spacebar, or Enter when focused). |

**Keyboard, DPI & Theme:** Included in Tab order (WS_TABSTOP). Press Space or Enter to activate; skipped when disabled.

---

<a id="ctrl-commandlink"></a>
### Command Link (`<commandlink>`)

**Win32 Class:** `BUTTON (BS_COMMANDLINK)` · **Aliases:** None

Modern Windows action button featuring a leading blue arrow icon (or UAC shield), a prominent primary title, and an optional explanatory note line underneath.

![Real Windows 11 screenshot of a native Vista+ command link with arrow icon, bold title, and note subtitle](../docs/public/images/controls/item-commandlink.png)

**When to use**
- Use inside wizards, setup assistants, or choice dialogs where each option needs a one-line explanation.
- Combine with shield for high-impact administrative choices (e.g., Install Service, Repair Driver).

**Avoid when**
- Do not use inside compact toolbars or dense inline rows — command links need ~54–64px height.

**Example — commandlink-wizard.waml**

```html
<window title="Setup Wizard" width="380">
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
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `text / title` | `string` | `inner text` | Primary bold action label. |
| `note` | `string` | `""` | Secondary descriptive subtitle set via BCM_SETNOTE. |
| `shield` | `bool` | `false` | Replaces the arrow icon with the native UAC shield badge. |
| `onclick` | `JS handler` | `—` | Runs when the command link is clicked. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Interactive and visibility state. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `cl.text` | `string` | Get or set the main title text. |
| `cl.enable() / cl.disable()` | `void` | Toggle enabled state. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onclick` | Fires on BN_CLICKED. |

**Keyboard, DPI & Theme:** Full Tab navigation (WS_TABSTOP) with Space/Enter activation.

---

<a id="ctrl-splitbutton"></a>
### Split Button (`<splitbutton>`)

**Win32 Class:** `BUTTON (BS_SPLITBUTTON)` · **Aliases:** None

Combines a default one-click primary action on the left with a dropdown chevron on the right that opens a native popup menu of secondary `<item>` choices.

![Real Windows 11 screenshot of a native split button showing Export and a dropdown chevron](../docs/public/images/controls/item-splitbutton.png)

**When to use**
- Use when one action is used 80% of the time (e.g., Export CSV) while 2–5 secondary variants (JSON, SQL, Print) belong in a compact dropdown.

**Avoid when**
- Do not use when there is no clear default action — use a regular `<menu>` or `<select>` instead.

**Example — splitbutton-export.waml**

```html
<window title="Report" width="320">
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
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `text / title` | `string` | `""` | Primary button label (place in text="..." since body holds `<item>` children). |
| `onclick` | `JS handler` | `—` | Runs when the main left portion of the button is clicked. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Enabled and visibility state. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `sb.text` | `string` | Read or change the button caption. |
| `sb.enable() / sb.disable()` | `void` | Toggle availability. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onclick` | Fires when the primary left area is clicked. |
| `<item onclick>` | Each child `<item title="..." onclick="..." />` fires when chosen from the dropdown menu. |

**Keyboard, DPI & Theme:** Tab-focusable; Space/Enter runs primary onclick, Down Arrow opens the attached dropdown menu.

---

<a id="ctrl-link"></a>
### Hyperlink (`<a>`)

**Win32 Class:** `SysLink` · **Aliases:** `<link>`

Native Windows SysLink control that renders an accessible blue underlined link for opening URLs, local paths, or triggering lightweight navigation actions.

![Real Windows 11 screenshot of a blue underlined native SysLink hyperlink](../docs/public/images/controls/item-link.png)

**When to use**
- Use for external documentation links (openUrl(...)), release notes, or secondary navigation inside forms and about dialogs.

**Avoid when**
- Do not use `<a>` for destructive or data-mutating commands like Delete or Submit — use `<button>`.

**Example — hyperlink.waml**

```html
<window title="About Waml" width="360">
  <label>Waml v3.0 — Native Win32 Compiler</label>
  <a onclick="openUrl('https://nadermkhan.github.io/waml/')">Read the official documentation</a>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `text / title` | `string` | `inner text` | Visible hyperlink text. |
| `onclick` | `JS handler` | `—` | Handler called on NM_CLICK / NM_RETURN. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Enabled and visibility state. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `lnk.text` | `string` | Read or update link caption. |
| `lnk.show() / lnk.hide()` | `void` | Show or hide the link. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onclick` | Fires via WM_NOTIFY (NM_CLICK or Enter key NM_RETURN). |

**Keyboard, DPI & Theme:** Focusable with Tab; activates on Enter.

---

## Form Inputs & Selection

Single-line text boxes, masked passwords, numeric spinners, multiline editors, dropdowns, checkboxes, radio groups, and modern pill toggle switches.

![Hand-drawn anatomy doodle comparing text input, password, number spinner, editable select, and choosing between checkbox, radio group, and toggle switch.](../docs/public/images/doodles/doodle-inputs.jpg)

*Form control anatomy and when to choose checkbox vs. radio group vs. instant toggle switch.*

<a id="ctrl-input"></a>
### Text & Typed Input (`<input>`)

**Win32 Class:** `EDIT (ES_AUTOHSCROLL; + msctls_updown32 when type="number")` · **Aliases:** `<input type="text|number|password|checkbox|radio|range|date|time|button">`

Single-line editable text box with native cue-banner placeholders, live oninput filtering, readonly mode, and HTML type="..." shorthands including type="number" (auto-buddied up/down spinner) and type="time".

![Real Windows 11 screenshot of a native Waml text input box with placeholder text](../docs/public/images/controls/item-input.png)

**When to use**
- Use for short single-line values: names, emails, search queries, file paths, or bounded numbers (type="number" min/max).
- Bind value={{state}} freely — Waml’s focus guard prevents background state updates from clobbering active typing or resetting the caret.

**Avoid when**
- Do not use `<input>` for multi-line paragraphs or logs — use `<textarea>` or `<richedit>`.
- Do not use plain `<input>` for secrets — use `<password>` or `<input type="password">`.

**Example — input-search.waml**

```html
<window title="Quick Search" width="400">
  <input id="q" placeholder="Type to filter..." oninput="onType()" />
  <label id="preview">Query: (empty)</label>
</window>

<script>
  function onType() {
    preview.text = "Query: " + q.value;
  }
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `type` | `text\|number\|password\|checkbox\|radio\|range\|date\|time\|button` | `text` | Selects HTML-aligned control behavior (order-independent). |
| `value / text` | `string \| {{state}}` | `""` | Initial text or reactive binding. |
| `placeholder` | `string` | `""` | Native Windows cue banner (EM_SETCUEBANNER) hidden while focused. |
| `min / max` | `int` | `0 / 100` | Numeric bounds when type="number". |
| `readonly / disabled` | `bool \| {{flag}}` | `false` | Read-only (copyable) or fully disabled. |
| `oninput / onchange` | `JS handler` | `—` | Fires on EN_CHANGE whenever text changes. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `inp.value / inp.text` | `string` | Read or set full dynamic UTF-8 text (no 4 KB cap). |
| `inp.focus() / inp.enable() / inp.disable()` | `void` | Focus or toggle availability. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `oninput` | Fires live on every keystroke (EN_CHANGE). |
| `onchange` | Alias for EN_CHANGE updates. |

**Keyboard, DPI & Theme:** Full Win32 EDIT shortcuts (Ctrl+A/C/V/X/Z, Home/End, Shift selection) and Tab navigation.

---

<a id="ctrl-password"></a>
### Password Input (`<password>`)

**Win32 Class:** `EDIT (ES_PASSWORD)` · **Aliases:** `<pass>`, `<input type="password">`

Single-line text box that masks entered characters with native Windows password bullets while keeping the real UTF-8 string accessible in script.

![Real Windows 11 screenshot of a native masked password input showing bullet dots](../docs/public/images/controls/item-password.png)

**When to use**
- Use for passwords, API tokens, passphrases, or secrets passed into crypto.protect() or http.setHeader().

**Avoid when**
- Do not store plaintext secrets in unencrypted files — wrap with crypto.protect() (Windows DPAPI) first.

**Example — password-login.waml**

```html
<window title="Sign In" width="360">
  <label>API Token</label>
  <password id="tok" placeholder="Enter token..." />
  <button onclick="login()">Connect</button>
</window>

<script>
  function login() {
    if (tok.value.length == 0) { warn("Token required", "Sign In"); return; }
    info("Token length: " + String(tok.value.length), "Sign In");
  }
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value / text` | `string` | `""` | Initial masked text. |
| `placeholder` | `string` | `""` | Native cue banner shown when empty. |
| `disabled / readonly / visible` | `bool \| {{flag}}` | `false / false / true` | Interactive and visibility flags. |
| `oninput / onchange` | `JS handler` | `—` | Fires on EN_CHANGE. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `pw.value / pw.text` | `string` | Read or replace the secret string. |
| `pw.focus() / pw.clear()` | `void` | Focus or clear the field. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `oninput / onchange` | Fires on EN_CHANGE. |

**Keyboard, DPI & Theme:** Blocks Ctrl+C copy out of the masked box automatically (native Windows ES_PASSWORD security).

---

<a id="ctrl-textarea"></a>
### Multiline Textarea (`<textarea>`)

**Win32 Class:** `EDIT (ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL)` · **Aliases:** `<memo>`

Scrollable multi-line text editor backed by dynamically sized UTF-8/UTF-16LE heap buffers, supporting large multi-kilobyte documents without truncation.

![Real Windows 11 screenshot of a multiline scrollable Waml textarea](../docs/public/images/controls/item-textarea.png)

**When to use**
- Use for notes, JSON/CSV payloads, commit messages, or plain-text editors paired with anchor="fill".
- Use readonly for selectable, copyable plain-text output.

**Avoid when**
- Do not use `<textarea>` when you need per-line syntax or status colors — use `<richedit>`.

**Example — textarea-editor.waml**

```html
<window title="Scratchpad" width="480" height="300" resizable="true">
  <textarea id="pad" anchor="fill" oninput="updateCount()">Start writing here...</textarea>
  <statusbar id="sb">Ready</statusbar>
</window>

<script>
  function updateCount() {
    sb.text = "Characters: " + String(pad.value.length);
  }
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value / text` | `string \| {{state}}` | `inner text` | Initial multi-line content. |
| `readonly / disabled / visible` | `bool \| {{flag}}` | `false / false / true` | Editing and visibility flags. |
| `bold / size / color` | `style` | `9pt Segoe UI` | Custom font styling. |
| `oninput / onchange` | `JS handler` | `—` | Fires on EN_CHANGE. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `ed.value / ed.text` | `string` | Read or write arbitrarily large UTF-8 text. |
| `ed.clear() / ed.focus()` | `void` | Clear contents or move caret into editor. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `oninput / onchange` | Fires on EN_CHANGE. |

**Keyboard, DPI & Theme:** Enter inserts a new line (ES_WANTRETURN); Ctrl+Tab or Tab cycles focus cleanly.

---

<a id="ctrl-checkbox"></a>
### Checkbox (`<checkbox>`)

**Win32 Class:** `BUTTON (BS_AUTOCHECKBOX)` · **Aliases:** `<chk>`, `<input type="checkbox">`

Standard boolean selection box for multi-select option lists and form settings committed on Save/Apply. Supports reactive checked={{flag}} binding.

![Real Windows 11 screenshot of a checked native Windows checkbox](../docs/public/images/controls/item-checkbox.png)

**When to use**
- Use when users can turn multiple independent options on or off before clicking Save/OK.
- Bind checked={{flag}} to synchronize checkbox state with reactive state variables.

**Avoid when**
- Do not use `<checkbox>` for mutually exclusive choices — use `<radiogroup>` with `<radio>`.
- For instant-effect settings outside Save/Cancel forms, prefer `<toggle>`.

**Example — checkbox-reactive.waml**

```html
<window title="Export Options" width="360">
  <checkbox id="incHdr" checked="{{headers}}" onchange="headers = incHdr.checked">Include CSV headers</checkbox>
  <button onclick="headers = !headers">Toggle via State</button>
</window>

<script>
  state headers: bool = true;
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `text / title` | `string` | `inner text` | Caption beside the checkbox. |
| `checked` | `bool \| {{flag}}` | `false` | Initial or reactive checked state. |
| `onclick / onchange` | `JS handler` | `—` | Fires when toggled. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `chk.checked / chk.value` | `bool / int` | Read or write checked state (BM_GETCHECK / BM_SETCHECK). |
| `chk.text` | `string` | Read or update caption. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onclick / onchange` | Fires on BN_CLICKED. |

**Keyboard, DPI & Theme:** Tab-focusable; press Spacebar to toggle checked state.

---

<a id="ctrl-radio"></a>
### Radio Button & Group (`<radio>`)

**Win32 Class:** `BUTTON (BS_AUTORADIOBUTTON + WS_GROUP)` · **Aliases:** `<radiogroup>`, `<input type="radio">`

Mutually exclusive option selector. Wrap each independent set of radio buttons inside `<radiogroup>` so Waml automatically sets WS_GROUP on the first item.

![Real Windows 11 screenshot of a selected native radio button](../docs/public/images/controls/item-radio.png)

**When to use**
- Use when the user must choose exactly one option out of 2–5 visible choices.
- Always wrap multiple separate sets in distinct `<radiogroup>` blocks.

**Avoid when**
- Do not use radio buttons for 6+ options — use `<select>` or `<listbox>` to save vertical space.
- Do not use a single standalone radio button — use `<checkbox>` or `<toggle>`.

**Example — radiogroup.waml**

```html
<window title="Density" width="320">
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
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `text / title` | `string` | `inner text` | Option caption. |
| `checked` | `bool \| {{flag}}` | `false` | Initial or reactive selected state. |
| `onclick / onchange` | `JS handler` | `—` | Fires when chosen. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `r.checked` | `bool` | Returns true if this radio button is currently selected. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onclick / onchange` | Fires on BN_CLICKED. |

**Keyboard, DPI & Theme:** Tab enters the group at the selected radio; Up/Down/Left/Right arrows switch selection within the `<radiogroup>`.

---

<a id="ctrl-toggle"></a>
### Toggle Switch (`<toggle>`)

**Win32 Class:** `WamlToggleClass (DPI-aware owner-drawn pill switch)` · **Aliases:** `<switch>`

Modern On/Off pill switch rendered natively with RoundRect + Ellipse + ClearType text, scaled per monitor DPI and automatically themed for Windows 11 Light and Dark Mode.

![Real Windows 11 screenshot of a native blue ON pill toggle switch labeled Hardware acceleration](../docs/public/images/controls/item-toggle.png)

**When to use**
- Use in settings panels when flipping a switch takes immediate effect without a Save button (e.g., Auto-sync, Dark UI, Hardware Acceleration).
- Bind checked={{flag}} to keep the pill synchronized with application state.

**Avoid when**
- Do not use `<toggle>` inside transactional Save/Cancel forms where changes do not apply immediately — use `<checkbox>`.

**Example — toggle-settings.waml**

```html
<window title="Settings" width="360">
  <toggle id="tgSync" checked="{{autoSync}}" onchange="autoSync = tgSync.checked">
    Auto-sync in background
  </toggle>
  <label>Sync enabled: {{autoSync}}</label>
</window>

<script>
  state autoSync: bool = true;
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `text / title` | `string` | `inner text` | Label rendered beside the pill switch. |
| `checked / value` | `bool \| {{flag}}` | `false` | Initial or reactive ON/OFF state. |
| `onclick / onchange` | `JS handler` | `—` | Fires immediately whenever flipped. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `tg.checked / tg.value` | `bool` | Read or set ON/OFF state (triggers instant repaint). |
| `tg.text` | `string` | Read or change caption beside the switch. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onclick / onchange` | Fires on click or Spacebar toggle. |

**Keyboard, DPI & Theme:** Focusable with Tab (WS_TABSTOP); press Spacebar or click anywhere on the pill/label to flip.

---

<a id="ctrl-select"></a>
### Select / Editable Combobox (`<select>`)

**Win32 Class:** `COMBOBOX (CBS_DROPDOWNLIST; CBS_DROPDOWN when editable)` · **Aliases:** `<dropdown>`, `<combo>`

Compact dropdown selector populated via `<option>` tags or script .add(). Add the editable attribute (CBS_DROPDOWN) when users should also be able to type a custom value.

![Real Windows 11 screenshot of a native dropdown combo box showing Windows x86-64](../docs/public/images/controls/item-select.png)

**When to use**
- Use for choosing one value from 4+ options without occupying vertical screen space.
- Add editable for address bars, search-with-history, or font-size inputs where users can either pick or type.

**Avoid when**
- Do not use `<select>` when users need to compare all items side-by-side or pick multiple items — use `<listbox>`.

**Example — select-editable.waml**

```html
<window title="Target Selector" width="380">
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
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value` | `int \| {{state}}` | `-1` | Zero-based selected item index. |
| `editable` | `bool` | `false` | Switches from pick-only (CBS_DROPDOWNLIST) to editable combobox (CBS_DROPDOWN). |
| `onchange` | `JS handler` | `—` | Fires on CBN_SELCHANGE when a dropdown option is picked. |
| `oninput` | `JS handler` | `—` | Fires on CBN_EDITCHANGE as the user types in an editable `<select>`. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `cb.index / cb.value` | `int` | Get or set selected index (0-based, -1 if none). |
| `cb.selectedText` | `string` | Returns selected option text (or typed text when editable). |
| `cb.text` | `string` | Read or write live edit box text on `<select editable>`. |
| `cb.count` | `int` | Total number of items (CB_GETCOUNT). |
| `cb.add(s) / cb.remove(i) / cb.clear()` | `void` | Mutate dropdown options dynamically. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onchange` | Fires on CBN_SELCHANGE. |
| `oninput` | Fires on CBN_EDITCHANGE (editable mode). |

**Keyboard, DPI & Theme:** Alt+Down opens the popup list; Up/Down navigates options; type-ahead matches prefixes.

---

<a id="ctrl-spinner"></a>
### Numeric Spinner (Up-Down) (`<spinner>`)

**Win32 Class:** `msctls_updown32 (UDM_SETRANGE32)` · **Aliases:** `<spin>`, `<input type="number">`

Native Windows up-down stepper control. Prefer `<input type="number" min="1" max="99" value="42" />` to automatically create an ES_NUMBER edit box with an attached spinner buddy, or place `<spinner>` right after an `<input>`.

![Real Windows 11 screenshot of a numeric input with attached native up-down spinner arrows showing 42](../docs/public/images/controls/item-spinner.png)

**When to use**
- Use for bounded integers where small ±1 increments are common (port numbers, retry counts, age, font size).

**Avoid when**
- Do not use for continuous visual adjustments where immediate preview matters — use `<slider>`.

**Example — number-spinner.waml**

```html
<window title="Server Config" width="320">
  <label>Worker threads (1–32)</label>
  <input id="workers" type="number" min="1" max="32" value="4" />
  <button onclick="info('Threads: ' + workers.value, 'Config')">Apply</button>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `min / max` | `int` | `0 / 100` | Enforced lower and upper integer bounds (UDM_SETRANGE32). |
| `value` | `int \| {{state}}` | `0` | Current numeric value. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `sp.value` | `int` | Read or set current 32-bit integer position (UDM_GETPOS32 / UDM_SETPOS32). |

**Keyboard, DPI & Theme:** Up and Down arrow keys increment/decrement inside the buddied numeric box.

---

## Ranges, Progress & Pickers

Determinate and marquee progress bars, ranged trackbar sliders, scrollbars, ISO date/time pickers, month calendars, IPv4 boxes, and hotkey capture fields.

![Hand-drawn anatomy doodle explaining determinate vs indeterminate progress bars, ranged sliders, ISO date/time pickers, calendar, IPv4 octets, and hotkey capture.](../docs/public/images/doodles/doodle-ranges-pickers.svg)

*Known vs. unknown progress indicators, ranged sliders, and native ISO 8601 date/time pickers.*

<a id="ctrl-progress"></a>
### Progress Bar (`<progress>`)

**Win32 Class:** `msctls_progress32 (PBM_SETRANGE32 / PBS_MARQUEE)` · **Aliases:** `<bar>`

Communicates determinate task completion across any custom min..max range, or animates continuously via indeterminate (PBS_MARQUEE) when total duration is unknown.

![Real Windows 11 screenshot of a green native progress bar at 68 percent](../docs/public/images/controls/item-progress.png)

**When to use**
- Use determinate value={{pct}} with min/max whenever you know total steps or bytes.
- Switch to indeterminate (or pb.indeterminate = true) for network or database waits longer than 1 second with unknown length.

**Avoid when**
- Do not use `<progress>` for user-adjustable values — use `<slider>`.

**Example — progress-modes.waml**

```html
<window title="Download" width="400">
  <label>Progress: {{pct}} / 200</label>
  <progress id="pb" min="0" max="200" value="{{pct}}" />
  <row>
    <button onclick="pct = pct + 25">+25</button>
    <button onclick="pb.indeterminate = true">Indeterminate</button>
  </row>
</window>

<script>
  state pct: int = 50;
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `min / max` | `int` | `0 / 100` | Lower and upper range bounds (PBM_SETRANGE32). |
| `value` | `int \| {{state}}` | `0` | Current filled progress position. |
| `indeterminate` | `bool` | `false` | Enables animated marquee mode (PBS_MARQUEE). |
| `visible` | `bool \| {{flag}}` | `true` | Show or hide the progress bar. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `pb.value` | `int` | Read or set current position (PBM_GETPOS / PBM_SETPOS). |
| `pb.indeterminate = bool` | `void` | Toggle animated marquee mode at runtime. |

**Keyboard, DPI & Theme:** Display-only status indicator; not keyboard focusable.

---

<a id="ctrl-slider"></a>
### Trackbar Slider (`<slider>`)

**Win32 Class:** `msctls_trackbar32 (TBM_SETRANGEMIN / TBM_SETRANGEMAX)` · **Aliases:** `<range>`, `<input type="range">`

Interactive horizontal trackbar for adjusting a value across a bounded min..max range with live WM_HSCROLL onchange updates (works in both main windows and modal dialogs).

![Real Windows 11 screenshot of a native trackbar slider with blue thumb at 72](../docs/public/images/controls/item-slider.png)

**When to use**
- Use for volume, zoom, opacity, or threshold settings where immediate visual feedback beats typing exact numbers.
- Pair with a live {{value}} label so the exact current number is always legible.

**Avoid when**
- Do not use for huge or exact integer ranges like 1..65535 TCP ports — use `<input type="number">`.

**Example — slider-volume.waml**

```html
<window title="Audio Mixer" width="380">
  <label>Master Volume: {{vol}}%</label>
  <slider id="sl" min="0" max="100" value="{{vol}}" onchange="vol = sl.value" />
</window>

<script>
  state vol: int = 70;
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `min / max` | `int` | `0 / 100` | Minimum and maximum slider endpoints. |
| `value` | `int \| {{state}}` | `0` | Initial or reactive thumb position. |
| `onchange` | `JS handler` | `—` | Runs continuously on WM_HSCROLL as the user drags. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `sl.value` | `int` | Read or set thumb position (TBM_GETPOS / TBM_SETPOS). |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onchange` | Fires on WM_HSCROLL (mouse drag or keyboard arrows). |

**Keyboard, DPI & Theme:** Left/Right arrows step by 1; PageUp/PageDown jump by larger increments; Home/End jump to min/max.

---

<a id="ctrl-scrollbar"></a>
### Standalone Scrollbar (`<scrollbar>`)

**Win32 Class:** `SCROLLBAR` · **Aliases:** `<scroll>`

Standalone horizontal Win32 scrollbar for custom panning or timeline scrubbing (e.g., scrubbing a custom `<canvas>` viewport).

![Real Windows 11 screenshot of a horizontal native Windows scrollbar](../docs/public/images/controls/item-scrollbar.png)

**When to use**
- Use when building a custom `<canvas>` timeline, waveform scrubber, or virtualized viewport.

**Avoid when**
- Do not manually wire a `<scrollbar>` just to scroll form controls — use `<scrollview>` instead.

**Example — scrollbar-scrub.waml**

```html
<window title="Timeline" width="400">
  <label id="pos">Offset: 25</label>
  <scrollbar id="scr" value="25" onchange="pos.text = 'Offset: ' + String(scr.value)" />
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value` | `int \| {{state}}` | `0` | Scroll thumb position (0–100). |
| `onchange` | `JS handler` | `—` | Runs on WM_HSCROLL. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `scr.value` | `int` | Get or set scroll thumb position (GetScrollPos / SetScrollPos). |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onchange` | Fires on WM_HSCROLL. |

**Keyboard, DPI & Theme:** Supports arrow keys and PageUp/PageDown when focused.

---

<a id="ctrl-datepicker"></a>
### Date & Time Picker (`<datepicker>`)

**Win32 Class:** `SysDateTimePick32 (DTM_GETSYSTEMTIME / DTM_SETSYSTEMTIME / DTS_TIMEFORMAT)` · **Aliases:** `<date>`, `<input type="date">`, `<input type="time">`

Native Windows date dropdown or time stepper control. Always reads and writes clean ISO 8601 strings ("YYYY-MM-DD" in date mode, "HH:MM:SS" when mode="time" or `<input type="time">`) regardless of user OS locale.

![Real Windows 11 screenshot of a native date picker showing 12/30/2026 with calendar dropdown button](../docs/public/images/controls/item-datepicker.png)

**When to use**
- Use for deadlines, birthdays, log filters, or schedules (mode="time" or `<input type="time">` for clock times).
- Pass .value directly into SQLite TEXT columns or JSON payloads — it is already ISO 8601.

**Avoid when**
- Do not use `<datepicker>` when the user needs to view a whole month grid at a glance — use `<calendar>`.

**Example — date-time-picker.waml**

```html
<window title="Schedule" width="380">
  <row>
    <datepicker id="dp" value="2026-12-30" onchange="show()" />
    <input id="tp" type="time" value="14:30:00" onchange="show()" />
  </row>
  <label id="iso">2026-12-30T14:30:00</label>
</window>

<script>
  function show() { iso.text = dp.value + "T" + tp.value; }
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value` | `ISO string` | `today / now` | "YYYY-MM-DD" for date mode, "HH:MM:SS" for time mode. |
| `mode` | `date \| time` | `date` | Set mode="time" (or use `<input type="time">`) for DTS_TIMEFORMAT. |
| `onchange` | `JS handler` | `—` | Fires on DTN_DATETIMECHANGE. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `dp.value` | `string` | Read or set ISO date ("YYYY-MM-DD") or ISO time ("HH:MM:SS"). |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onchange` | Fires via WM_NOTIFY (DTN_DATETIMECHANGE). |

**Keyboard, DPI & Theme:** Left/Right moves between year/month/day (or hour/min/sec) segments; Up/Down increments; Alt+Down opens calendar popup.

---

<a id="ctrl-calendar"></a>
### Month Calendar (`<calendar>`)

**Win32 Class:** `SysMonthCal32 (MCM_GETCURSEL / MCM_SETCURSEL)` · **Aliases:** `<cal>`

Always-visible native monthly calendar grid for picking dates visually, backed by real MCM_GETCURSEL / MCM_SETCURSEL ISO "YYYY-MM-DD" strings.

![Real Windows 11 screenshot of a full December 2026 native month calendar grid](../docs/public/images/controls/item-calendar.png)

**When to use**
- Use in booking screens, planners, or dashboard sidebars where seeing weekdays and month context matters.

**Avoid when**
- Avoid in compact forms — use `<datepicker>` instead.

**Example — calendar-picker.waml**

```html
<window title="Planner" width="320" height="310">
  <calendar id="cal" value="2026-12-30" onchange="lbl.text = 'Picked: ' + cal.value" />
  <label id="lbl">Picked: 2026-12-30</label>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value` | `ISO YYYY-MM-DD` | `today` | Initially selected date. |
| `onchange` | `JS handler` | `—` | Fires on MCN_SELCHANGE / MCN_SELECT. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `cal.value` | `string` | Read or set selected date in ISO "YYYY-MM-DD" format. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onchange` | Fires via WM_NOTIFY (MCN_SELCHANGE). |

**Keyboard, DPI & Theme:** Arrow keys move across days/weeks; PageUp/PageDown switch months.

---

<a id="ctrl-ip"></a>
### IPv4 Address Input (`<ip>`)

**Win32 Class:** `SysIPAddress32 (IPM_GETADDRESS / IPM_SETADDRESS)` · **Aliases:** `<ipinput>`

Structured four-octet IPv4 address field that enforces 0–255 numeric bounds per octet automatically and reads/writes standard dotted-quad strings ("192.168.1.42").

![Real Windows 11 screenshot of a native 4-octet IPv4 box showing 192.168.1.42](../docs/public/images/controls/item-ip.png)

**When to use**
- Use in network utilities, firewall tools, router configs, or LAN server settings requiring valid IPv4 addresses.

**Avoid when**
- Do not use for hostnames, URLs, or IPv6 addresses — use `<input>`.

**Example — ip-address.waml**

```html
<window title="Network" width="320">
  <label>Gateway IPv4</label>
  <ip id="gw" value="192.168.1.1" />
  <button onclick="info('Target: ' + gw.value, 'Network')">Ping</button>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value` | `string ("a.b.c.d")` | `0.0.0.0` | Initial IPv4 address. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `ip.value` | `string` | Get or set dotted IPv4 string ("10.0.0.1"). |

**Keyboard, DPI & Theme:** Pressing dot (.) or typing 3 digits advances automatically to the next octet; Left/Right arrows navigate octets.

---

<a id="ctrl-hotkey"></a>
### Hotkey Capture Input (`<hotkey>`)

**Win32 Class:** `msctls_hotkey32 (HKM_GETHOTKEY / HKM_SETHOTKEY)` · **Aliases:** `<shortcut>`

Captures arbitrary keyboard shortcut combinations (Ctrl/Shift/Alt + Virtual Key) directly from user keypresses as a packed Win32 hotkey word.

![Real Windows 11 screenshot of a native Windows hotkey capture field showing None](../docs/public/images/controls/item-hotkey.png)

**When to use**
- Use in preferences dialogs so users can customize keyboard shortcuts without typing key names manually.

**Avoid when**
- Do not use for fixed menu shortcuts — declare shortcut="Ctrl+S" directly on `<item>` inside `<menu>`.

**Example — hotkey-capture.waml**

```html
<window title="Shortcuts" width="320">
  <label>Quick Launch Shortcut</label>
  <hotkey id="hk" />
  <button onclick="info('Code: ' + String(hk.value), 'Shortcuts')">Save Shortcut</button>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value` | `int (packed VK/mod)` | `0` | Initial packed Win32 hotkey word. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `hk.value` | `int` | Read or set packed hotkey value (low byte = VK, high byte = HOTKEYF_* modifiers). |

**Keyboard, DPI & Theme:** Focus the field and press any modifier + key combination; press Backspace to clear to None.

---

## Collections, Trees & Tables

Action toolbars, tabbed views with automatic panel switching, single- and multi-select listboxes, hierarchical tree views, and multi-column checkbox tables.

![Hand-drawn anatomy doodle explaining toolbars, tabs with automatic tab panels, checkbox tables, expandable trees, and single vs multi-select listboxes.](../docs/public/images/doodles/doodle-collections.jpg)

*Structured navigation and data presentation across toolbars, tabs, tables, trees, and listboxes.*

<a id="ctrl-toolbar"></a>
### Action Toolbar (`<toolbar>`)

**Win32 Class:** `ToolbarWindow32 (TBSTYLE_FLAT | TBSTYLE_LIST)` · **Aliases:** None

Top-aligned flat command strip hosting high-frequency actions (`<item title="..." onclick="..." />`) separated by vertical dividers (`<hr />`).

![Real Windows 11 screenshot of a top native action toolbar showing New, Open, Save, separator, and Build](../docs/public/images/controls/item-toolbar.png)

**When to use**
- Use in editors, viewers, and productivity tools to keep the 4–7 most common commands one click away.

**Avoid when**
- Do not cram 20+ items into a single toolbar — put secondary actions in top-level `<menu>` bars.

**Example — toolbar-strip.waml**

```html
<window title="Editor" width="480" height="260">
  <toolbar x="0" y="0" w="480" h="30">
    <item title="New" onclick="ed.clear()" />
    <item title="Save" onclick="info('Saved', 'Editor')" />
    <hr />
    <item title="Quit" onclick="close()" />
  </toolbar>
  <textarea id="ed" x="12" y="40" w="456" h="200">Ready...</textarea>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `child <item>` | `title, onclick` | `—` | Adds a flat toolbar button. |
| `child <hr />` | `separator` | `—` | Adds a vertical divider between action groups. |
| `visible` | `bool \| {{flag}}` | `true` | Show or hide toolbar. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `tb.show() / tb.hide()` | `void` | Toggle toolbar visibility. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `<item onclick>` | Fires via WM_COMMAND when the toolbar button is clicked. |

**Keyboard, DPI & Theme:** Supports standard toolbar activation and pairs cleanly with `<menu>` Ctrl+* accelerators.

---

<a id="ctrl-tabs"></a>
### Tabs & Declarative Tab Panels (`<tabs>`)

**Win32 Class:** `SysTabControl32 (TCM_GETCURSEL / TCM_SETCURSEL)` · **Aliases:** `<tab>`

Multi-view navigation strip. Populate simple tab headers with `<option>`, or nest child controls inside `<tab title="...">`...</tab> so Waml automatically shows and hides each panel on switch.

![Real Windows 11 screenshot of a native tab strip showing Overview, Tasks, and Settings](../docs/public/images/controls/item-tabs.png)

**When to use**
- Use to divide settings or dashboards into 2–6 sibling views without opening new windows.
- Prefer declarative `<tab title="...">` panels over manual .show()/.hide() boilerplate.

**Avoid when**
- Avoid deeply nested tabs inside tabs — use a left `<tree>` or `<listbox>` master-detail layout instead.

**Example — tabs-panels.waml**

```html
<window title="Preferences" width="420" height="240">
  <tabs id="nav" x="14" y="14" w="392" h="200">
    <tab title="General">
      <checkbox checked="true">Launch at login</checkbox>
    </tab>
    <tab title="Network">
      <input placeholder="Proxy URL..." />
    </tab>
  </tabs>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value` | `int \| {{state}}` | `0` | Zero-based active tab index. |
| `onchange` | `JS handler` | `—` | Fires on TCN_SELCHANGE. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `nav.index / nav.value` | `int` | Get or set active tab index (auto-syncs declarative `<tab>` panels). |
| `nav.count` | `int` | Total tab count (TCM_GETITEMCOUNT). |
| `nav.add(title) / nav.clear()` | `void` | Dynamically append or clear tabs. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onchange` | Fires via WM_NOTIFY (TCN_SELCHANGE). |

**Keyboard, DPI & Theme:** Tab focuses the tab strip; Left/Right arrows switch between tabs.

---

<a id="ctrl-listbox"></a>
### Listbox (Single & Multi-Select) (`<listbox>`)

**Win32 Class:** `LISTBOX (LBS_NOTIFY; + LBS_MULTIPLESEL | LBS_EXTENDEDSEL when multiple)` · **Aliases:** `<list>`

Vertical scrollable list of selectable items supporting single selection (.index, .selectedText) or multi-selection via multiple (.selectedItems(): int[]) and ondblclick.

![Real Windows 11 screenshot of a scrollable native listbox with Beta highlighted](../docs/public/images/controls/item-listbox.png)

**When to use**
- Use when users benefit from seeing several items at once without opening a dropdown.
- Add multiple when users should Ctrl+Click or Shift+Click multiple items for batch actions.

**Avoid when**
- Do not use `<listbox>` for multi-column records with headers — use `<table>`.

**Example — listbox-select.waml**

```html
<window title="Environments" width="340" height="220">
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
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value` | `int \| {{state}}` | `-1` | Initially selected item index. |
| `multiple` | `bool` | `false` | Enables Ctrl/Shift multi-selection (LBS_MULTIPLESEL \| LBS_EXTENDEDSEL). |
| `onchange / ondblclick` | `JS handler` | `—` | Fires on LBN_SELCHANGE / LBN_DBLCLK. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `lb.index / lb.value` | `int` | Selected index in single-select mode (-1 if none). |
| `lb.selectedText` | `string` | UTF-8 text of the currently selected item. |
| `lb.selectedItems()` | `int[]` | Returns array of all selected indices when multiple is enabled. |
| `lb.count` | `int` | Total item count (LB_GETCOUNT). |
| `lb.add(s) / lb.remove(i) / lb.clear()` | `void` | Add, delete, or clear items. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onchange` | Fires on LBN_SELCHANGE. |
| `ondblclick` | Fires on LBN_DBLCLK. |

**Keyboard, DPI & Theme:** Up/Down arrows navigate; Shift+Arrow or Ctrl+Click selects ranges when multiple is set.

---

<a id="ctrl-tree"></a>
### Hierarchical Tree View (`<tree>`)

**Win32 Class:** `SysTreeView32 (TVS_HASLINES | TVS_HASBUTTONS | TVS_LINESATROOT)` · **Aliases:** `<treeview>`

Expandable parent-child hierarchy with native connecting lines and collapse buttons. Build nested trees with .add() -> HTREEITEM, .addChild(parent, text), .expand(item), and read the focused node via .selected.

![Real Windows 11 screenshot of an expanded native tree view showing waml-app, src, main.waml, and db.waml](../docs/public/images/controls/item-tree.png)

**When to use**
- Use for folder explorers, registry browsers, JSON/XML inspectors, or categorized navigation sidebars.

**Avoid when**
- Do not use `<tree>` for flat lists without hierarchy — use `<listbox>` or `<table>`.

**Example — tree-explorer.waml**

```html
<window title="Project Tree" width="340" height="240" onload="populate()">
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
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `onchange / ondblclick` | `JS handler` | `—` | Fires on TVN_SELCHANGEDW / NM_DBLCLK. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `tr.add(text)` | `int (HTREEITEM)` | Inserts a root node and returns its handle. |
| `tr.addChild(parent, text)` | `int (HTREEITEM)` | Inserts a nested child node under parent. |
| `tr.expand(item)` | `void` | Expands a parent node (TVM_EXPAND). |
| `tr.selected / tr.value` | `string` | Returns UTF-8 text of the currently selected node. |
| `tr.count / tr.clear()` | `int / void` | Total node count (TVM_GETCOUNT) or clear all nodes. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onchange` | Fires on TVN_SELCHANGEDW. |
| `ondblclick` | Fires on NM_DBLCLK. |

**Keyboard, DPI & Theme:** Up/Down move across visible nodes; Right expands or enters children; Left collapses or jumps to parent.

---

<a id="ctrl-table"></a>
### Multi-Column Data Table (`<table>`)

**Win32 Class:** `SysListView32 (LVS_REPORT | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES; + LVS_EX_CHECKBOXES)` · **Aliases:** `<listview>`, `<grid>`

Report-mode native Windows table supporting HTML `<thead>`/`<th>`/`<tr>`/`<td>` markup or columns="A,B,C", full-row selection, optional row checkboxes, and dynamic cell read/write.

![Real Windows 11 screenshot of a multi-column native table with row checkboxes and gridlines](../docs/public/images/controls/item-table.png)

**When to use**
- Use for structured multi-column records: SQLite query results, file lists, tasks, logs, or invoices.
- Add checkboxes to let users tick multiple rows for batch delete, export, or install.

**Avoid when**
- Avoid `<table>` for single-column pick lists — `<listbox>` is lighter and simpler.

**Example — table-checkboxes.waml**

```html
<window title="Tasks" width="440" height="240" onload="init()">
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
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `columns` | `CSV string` | `"Items"` | Comma-separated column headers (or use `<thead>``<tr>``<th>`...</th></tr></thead>). |
| `checkboxes` | `bool` | `false` | Adds native row checkboxes (LVS_EX_CHECKBOXES). |
| `onchange / ondblclick` | `JS handler` | `—` | Fires on LVN_ITEMCHANGED / NM_DBLCLK. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `tbl.addColumn(title[, width])` | `void` | Appends a column dynamically. |
| `tbl.addRow(array)` | `int` | Appends a row from an array of cell strings. |
| `tbl.getCell(row, col) / tbl.setCell(r, c, txt)` | `string / void` | Reads or updates an individual cell. |
| `tbl.isChecked(row) / tbl.setChecked(row, bool)` | `bool / void` | Gets or sets checkbox state when checkboxes is enabled. |
| `tbl.index / tbl.rowCount / tbl.count / tbl.clear()` | `int / void` | Selected row index, total row count, or clear all rows. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `onchange` | Fires on LVN_ITEMCHANGED. |
| `ondblclick` | Fires on NM_DBLCLK. |

**Keyboard, DPI & Theme:** Up/Down navigate rows; Space toggles the row checkbox when checkboxes is enabled; columns resize via header dividers.

---

## Containers, Layout & Dropzone

Styled surface cards, titled group frames, horizontal rules, scrollable viewports, live two-pane splitters, native file drop zones, and multi-part status bars.

![Hand-drawn anatomy doodle explaining colored panel cards, group frames, resizable two-pane splitters, clipped scrollview viewports, dashed file dropzones, and multi-part statusbars.](../docs/public/images/doodles/doodle-containers.svg)

*Visual grouping, master-detail splitters, scrollable viewports, Explorer drag-and-drop, and status panes.*

<a id="ctrl-panel"></a>
### Styled Surface Panel / Card (`<panel>`)

**Win32 Class:** `WamlPanelClass (WM_PAINT + transparent WM_CTLCOLORSTATIC)` · **Aliases:** `<card>`

Native child container that paints a custom solid background (bg="#RRGGBB") and optional 1px border while automatically rendering nested `<label>` children transparently over its surface in both Light and Dark Mode.

![Real Windows 11 screenshot of a soft blue bordered panel card showing Binary Footprint 25.6 KB](../docs/public/images/controls/item-panel.png)

**When to use**
- Use for KPI stat cards, callout banners, inspector sidebars, or visual grouping sections.

**Avoid when**
- Do not use `<panel>` when a classic titled outline frame is clearer — use `<group title="...">`.

**Example — panel-kpi.waml**

```html
<window title="Metrics" width="300" height="160">
  <panel x="20" y="20" w="260" h="110" bg="#EEF4FF" border>
    <label x="16" y="14" color="#1E40AF" bold>BINARY SIZE</label>
    <h1 x="16" y="38" color="#1E3A8A">25.6 KB</h1>
    <label x="16" y="76" color="#3B82F6">Zero external DLLs</label>
  </panel>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `bg` | `#RRGGBB` | `surface auto` | Custom card background color. |
| `border` | `bool` | `false` | Draws a crisp 1px theme-aware outline around the panel. |
| `visible` | `bool \| {{flag}}` | `true` | Show or hide the panel and all nested children. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `pn.show() / pn.hide()` | `void` | Toggle visibility of the panel and its children. |

**Keyboard, DPI & Theme:** Forwards child WM_COMMAND, WM_NOTIFY, and WM_HSCROLL seamlessly to the parent window.

---

<a id="ctrl-group"></a>
### Group Box Frame (`<group>`)

**Win32 Class:** `BUTTON (BS_GROUPBOX)` · **Aliases:** `<fieldset>`, `<box>`

Classic Windows titled group outline used to visually cluster related form controls under a concise section title.

![Real Windows 11 screenshot of a native titled group box labeled Connection Settings](../docs/public/images/controls/item-group.png)

**When to use**
- Use to separate distinct sections of a settings window or modal dialog (e.g., Connection Settings, Preferences).

**Avoid when**
- Avoid nesting group boxes inside group boxes — use `<tabs>` or `<hr>` dividers instead.

**Example — group-frame.waml**

```html
<window title="Settings" width="340" height="160">
  <group x="16" y="14" w="308" h="120" title="Connection">
    <label x="30" y="42">Host</label>
    <input x="90" y="39" w="214" value="127.0.0.1" />
    <checkbox x="30" y="76" checked="true">Use TLS 1.3</checkbox>
  </group>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `title / text` | `string` | `""` | Legend text embedded in the top border. |
| `bold / size / color` | `style` | `default` | Optional custom legend styling. |
| `visible` | `bool \| {{flag}}` | `true` | Show or hide frame. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `grp.text` | `string` | Read or update group box legend title. |

**Keyboard, DPI & Theme:** Visual grouping frame; skipped during Tab navigation.

---

<a id="ctrl-hr"></a>
### Horizontal Rule / Divider (`<hr>`)

**Win32 Class:** `STATIC (SS_ETCHEDHORZ)` · **Aliases:** `<divider>`, `<sep>`

Subtle etched horizontal rule for separating sections, form content from footer action buttons, or items inside `<menu>` and `<toolbar>`.

![Real Windows 11 screenshot of a crisp native horizontal etched divider line](../docs/public/images/controls/item-hr.png)

**When to use**
- Use between form content and footer Save/Cancel buttons, or between menu/toolbar item groups.

**Avoid when**
- Do not draw boxes out of multiple `<hr>` lines — use `<panel border>` or `<group>`.

**Example — divider-footer.waml**

```html
<window title="Confirm" width="340">
  <label>Delete 3 temporary build artifacts?</label>
  <hr />
  <row>
    <button onclick="close()">Delete</button>
    <button onclick="close()">Cancel</button>
  </row>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `x / y / w / h / anchor` | `layout` | `auto width, 2px high` | Optional geometry and resize anchoring. |
| `visible` | `bool \| {{flag}}` | `true` | Show or hide divider. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `sep.show() / sep.hide()` | `void` | Toggle visibility. |

**Keyboard, DPI & Theme:** Decorative separator; skipped during Tab navigation.

---

<a id="ctrl-scrollview"></a>
### Scrollable Viewport (`<scrollview>`)

**Win32 Class:** `WamlScrollClass (ScrollWindowEx + WM_VSCROLL + WM_MOUSEWHEEL)` · **Aliases:** `<div scrollable>`

Bounded native child viewport that automatically computes content overflow height, attaches a vertical scrollbar, and scrolls nested child controls via mouse wheel or scrollbar thumb.

![Real Windows 11 screenshot of a native scrollable viewport with vertical scrollbar and nested rows](../docs/public/images/controls/item-scrollview.png)

**When to use**
- Use for long settings forms or checklists taller than the window height.

**Avoid when**
- Do not wrap a `<textarea>`, `<listbox>`, `<tree>`, or `<table>` inside `<scrollview>` — those controls already have built-in native scrolling.

**Example — scrollview-form.waml**

```html
<window title="Long Form" width="400" height="220">
  <scrollview x="16" y="16" w="368" h="170" scrollable>
    <label>Field 1</label><input placeholder="Value 1" />
    <label>Field 2</label><input placeholder="Value 2" />
    <label>Field 3</label><input placeholder="Value 3" />
    <label>Field 4</label><input placeholder="Value 4" />
  </scrollview>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `scrollable` | `bool` | `true on <scrollview>` | Required when using `<div scrollable>` alias. |
| `anchor / flex` | `layout` | `—` | Reflows viewport on resizable windows. |
| `visible` | `bool \| {{flag}}` | `true` | Show or hide viewport. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `sv.show() / sv.hide()` | `void` | Toggle viewport visibility. |

**Keyboard, DPI & Theme:** Supports mouse wheel (WM_MOUSEWHEEL) and scrollbar arrow/page scrolling while forwarding child events to the window.

---

<a id="ctrl-splitter"></a>
### Two-Pane Resizable Splitter (`<splitter>`)

**Win32 Class:** `WamlSplitClass (live 6px drag divider + WM_PAINT + WM_SIZE)` · **Aliases:** `<split>`, `<pane>`

Divides an area into two side-by-side `<pane>` children separated by a draggable 6px native divider bar. Supports live mouse dragging, window resize refitting (WM_SIZE), and programmatic sp.value = px.

![Real Windows 11 screenshot of a two-pane resizable splitter with a 6px vertical divider bar](../docs/public/images/controls/item-splitter.png)

**When to use**
- Use for master-detail layouts: `<tree>` on the left + `<textarea>`/`<richedit>` on the right, or request/response panes.

**Avoid when**
- Avoid splitters in narrow dialogs (<400px wide) where panes become cramped.

**Example — splitter-ide.waml**

```html
<window title="Inspector" width="560" height="320" resizable="true">
  <splitter id="sp" x="12" y="12" w="536" h="280" split="200" anchor="fill">
    <pane><listbox><option>main.waml</option><option>db.waml</option></listbox></pane>
    <pane><textarea value="Select a file to inspect..." /></pane>
  </splitter>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `split / value` | `int (logical px) \| {{state}}` | `180` | Initial or programmatic left pane width in logical pixels. |
| `anchor / flex` | `layout` | `—` | Use anchor="fill" on resizable windows so both panes refit automatically. |
| `visible` | `bool \| {{flag}}` | `true` | Show or hide splitter. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `sp.value` | `int` | Read divider position or assign sp.value = 240 to reposition panes immediately. |

**Keyboard, DPI & Theme:** Hovering over the 6px bar displays IDC_SIZEWE; drag to resize with safe 48px minimum clamping.

---

<a id="ctrl-dropzone"></a>
### File Drag-and-Drop Zone (`<dropzone>`)

**Win32 Class:** `WamlDropClass (DragAcceptFiles + WM_DROPFILES)` · **Aliases:** None

Dedicated native drag-and-drop target card painted with a dashed accent border and centered prompt. Dropping any file from Windows Explorer populates event.file and triggers ondrop.

![Real Windows 11 screenshot of a dashed blue rounded dropzone reading Drop a file here (WM_DROPFILES)](../docs/public/images/controls/item-dropzone.png)

**When to use**
- Use in file converters, hashers (crypto.sha256), log analyzers, or image viewers so users can drop files without opening a modal picker.

**Avoid when**
- Note: Windows UIPI blocks drag-and-drop from non-elevated Explorer into uac="admin" processes.

**Example — dropzone-hasher.waml**

```html
<window title="SHA-256 Hasher" width="420" height="220">
  <dropzone id="dz" h="100" ondrop="hashDropped()">Drop any file here to hash</dropzone>
  <label id="out">Waiting for file...</label>
</window>

<script>
  import { sha256 } from std.crypto;
  function hashDropped() {
    let data: string = readFile(event.file);
    out.text = "SHA-256: " + sha256(data).slice(0, 16) + "...";
  }
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `text / title` | `string` | `inner text` | Centered instructional text inside the dashed target. |
| `ondrop` | `JS handler` | `—` | Runs when a file is dropped; read path via event.file. |
| `disabled / visible` | `bool \| {{flag}}` | `false / true` | Availability and visibility. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `dz.text` | `string` | Update the prompt text inside the drop target. |
| `event.file` | `string` | Full UTF-8 path of the dropped file inside ondrop. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `ondrop` | Fires on WM_DROPFILES with event.file populated. |

**Keyboard, DPI & Theme:** Pair with a Browse `<button onclick="openFile(...)">` alongside `<dropzone>` for keyboard-only users.

---

<a id="ctrl-statusbar"></a>
### Multi-Part Status Bar (`<statusbar>`)

**Win32 Class:** `msctls_statusbar32 (SB_SETPARTS / SB_SETTEXTW)` · **Aliases:** `<status>`

Auto-docked bottom strip displaying live system status. Supports single-text mode (sb.text = "...") or multi-part DPI-scaled panes via parts="180,140,-1" and sb.setPart(idx, text).

![Real Windows 11 screenshot of a bottom-docked 3-pane statusbar showing Ready, UTF-8, and Ln 1, Col 1](../docs/public/images/controls/item-statusbar.png)

**When to use**
- Use to surface non-blocking status feedback: row counts, encoding, cursor position, or active theme.

**Avoid when**
- Do not place coordinates (x/y/w/h) on `<statusbar>` — it docks automatically to the bottom of `<window>` (E0207 otherwise).

**Example — statusbar-parts.waml**

```html
<window title="Notes" width="460" height="220" onload="init()">
  <textarea id="ed" h="140">Hello multi-part statusbar</textarea>
  <statusbar id="sb" parts="180,120,-1" />
</window>

<script>
  function init() {
    sb.setPart(0, "Ready");
    sb.setPart(1, "UTF-8");
    sb.setPart(2, "Windows PE64");
  }
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `text` | `string \| {{state}}` | `""` | Single-pane caption text. |
| `parts` | `CSV widths ("180,140,-1")` | `single pane` | Logical pixel widths for each pane (-1 stretches the last pane to the right edge). |
| `visible` | `bool \| {{flag}}` | `true` | Show or hide the status bar. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `sb.text` | `string` | Read or set pane 0 text. |
| `sb.setPart(idx, text)` | `void` | Update a specific pane (0..15) via SB_SETTEXTW. |
| `sb.setParts(csv)` | `void` | Reconfigure pane widths dynamically via SB_SETPARTS. |

**Keyboard, DPI & Theme:** Passive status region; automatically repositions on WM_SIZE and WM_DPICHANGED.

---

## Graphics, Media & Rich Text

GDI+ image viewers (disk or single-EXE embedded), double-buffered 2D drawing canvases, and color-coded rich text / log viewers.

![Hand-drawn anatomy doodle explaining disk vs embedded img resources, off-screen double-buffered canvas BitBlt, color-coded richedit logs, and dependency-tracked reactive state with focus guard.](../docs/public/images/doodles/doodle-graphics-state.svg)

*Embedded image loading, zero-flicker BitBlt canvas compositing, rich logs, and reactive state flow.*

<a id="ctrl-img"></a>
### Image Viewer (Disk & Embedded) (`<img>`)

**Win32 Class:** `WamlGfxClass (gdiplus.dll GdipLoadImageFromFile / GdipLoadImageFromStream)` · **Aliases:** `<image>`

Renders PNG, JPEG, or BMP images via GDI+. Prefix the path with embed: (e.g., src="embed:logo.png") to bundle raw image bytes inside your standalone .exe’s .rsrc section at compile time.

![Real Windows 11 screenshot of a crisp embedded blue W emblem rendered inside an img control](../docs/public/images/controls/item-img.png)

**When to use**
- Use embed: for app logos, empty-state illustrations, or badges so your .exe ships as one self-contained file.
- Use plain disk paths for runtime photo previews (pic.src = openFile()).

**Avoid when**
- Avoid loading huge unresized images repeatedly inside tight timers; decode once or draw onto `<canvas>`.

**Example — img-embed.waml**

```html
<window title="About" width="360" height="160">
  <row>
    <img id="logo" src="embed:logo.png" w="64" h="64" />
    <col>
      <h2>Waml Studio</h2>
      <label>Single-EXE embedded asset</label>
    </col>
  </row>
</window>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `src` | `path \| "embed:path"` | `""` | Disk path or compile-time embedded resource (missing embed: fails with E0403). |
| `visible` | `bool \| {{flag}}` | `true` | Show or hide image. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `pic.src = path` | `void` | Swap the displayed image dynamically from disk or embed:. |

**Keyboard, DPI & Theme:** Non-interactive visual media element.

---

<a id="ctrl-canvas"></a>
### Double-Buffered 2D Canvas (`<canvas>`)

**Win32 Class:** `WamlGfxClass (CreateCompatibleDC + BitBlt)` · **Aliases:** None

Off-screen double-buffered 2D drawing surface that blits atomically on WM_PAINT with zero flicker. Supports rectangles, lines, circles, ClearType text, and embedded/disk images.

![Real Windows 11 screenshot of a dark double-buffered 2D canvas showing colored bars and a pink circle](../docs/public/images/controls/item-canvas.png)

**When to use**
- Use for bar/line charts, sparklines, status gauges, diagrams, or custom visual previews.

**Avoid when**
- Do not recreate standard buttons or forms on `<canvas>` — native Win32 controls give you accessibility, Dark Mode, and Tab focus for free.

**Example — canvas-chart.waml**

```html
<window title="Chart" width="320" height="220" onload="draw()">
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
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `x / y / w / h / anchor` | `layout` | `auto` | Canvas bounding rectangle. |
| `visible` | `bool \| {{flag}}` | `true` | Show or hide canvas. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `cv.clear([rgb])` | `void` | Fills back-buffer with 0xRRGGBB color (default black). |
| `cv.fillRect(x, y, w, h, rgb) / cv.drawRect(...)` | `void` | Draws filled or 1px outlined rectangle. |
| `cv.drawLine(x1, y1, x2, y2, rgb)` | `void` | Draws a line segment. |
| `cv.fillCircle(cx, cy, r, rgb)` | `void` | Draws a filled circle. |
| `cv.drawText(x, y, text, rgb)` | `void` | Renders ClearType UTF-16LE text. |
| `cv.drawImage(x, y, w, h, pathOrEmbed)` | `void` | Draws a scaled PNG/JPEG/BMP image. |

**Keyboard, DPI & Theme:** Drawing surface; pair with `<button>`, `<slider>`, or `<timer>` to trigger redraws.

---

<a id="ctrl-richedit"></a>
### Rich Text & Colored Log Viewer (`<richedit>`)

**Win32 Class:** `RICHEDIT50W (msftedit.dll)` · **Aliases:** `<codeedit>`

Native Windows RichEdit 5.0 editor (lazily loading msftedit.dll only when used) with .append(text, 0xRRGGBB) for color-coded build logs, terminal output, and syntax-highlighted viewers.

![Real Windows 11 screenshot of a native richedit box with blue INFO, green OK, and amber WARN lines](../docs/public/images/controls/item-richedit.png)

**When to use**
- Use for build consoles, HTTP response inspectors, SQL logs, or code editors where color-coded lines improve scanning.

**Avoid when**
- For plain uncolored text editing, `<textarea>` is slightly lighter because it requires no msftedit.dll load.

**Example — richedit-console.waml**

```html
<window title="Build Output" width="460" height="240" onload="logDemo()">
  <richedit id="out" h="170" readonly />
</window>

<script>
  function logDemo() {
    out.append("[INFO] Compiling app.waml...
", 0x0D6EFD);
    out.append("[OK]   Built app.exe (26 KB)
", 0x198754);
    out.append("[WARN] Unused variable 'tmp'
", 0xD97706);
  }
</script>
```

**Attributes**

| Attribute | Type | Default | Description |
|---|---|---|---|
| `value / text` | `string \| {{state}}` | `inner text` | Initial plain text. |
| `readonly / disabled / visible` | `bool \| {{flag}}` | `false / false / true` | Read-only log mode or editable mode. |
| `bold / size / color` | `style` | `9pt Segoe UI` | Base font settings. |
| `oninput / onchange` | `JS handler` | `—` | Fires on EN_CHANGE. |

**Script API**

| Member | Returns / Type | Description |
|---|---|---|
| `re.append(text[, 0xRRGGBB])` | `void` | Appends colored UTF-16LE text and auto-scrolls to the end. |
| `re.value / re.text / re.clear()` | `string / void` | Read, replace, or clear contents. |

**Events**

| Event | Trigger & Payload |
|---|---|
| `oninput / onchange` | Fires on EN_CHANGE. |

**Keyboard, DPI & Theme:** Full RichEdit selection, undo/redo (Ctrl+Z/Y), clipboard, and mouse-wheel scrolling.

---
