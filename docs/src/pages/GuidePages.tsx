import { useMemo, useState } from 'react';
import { Callout } from '../components/Callout';
import { CodeBlock } from '../components/CodeBlock';
import { GALLERY_TABS, SPECS } from '../data/site';
import { SNIPPETS } from '../data/troubleshooting';
import type { GalleryTab, PageId } from '../types';

interface GuideProps {
  pageId: PageId;
  onNavigate: (pageId: PageId, anchor?: string) => void;
}

export function GuidePages({ pageId, onNavigate }: GuideProps) {
  const [galleryTab, setGalleryTab] = useState<GalleryTab['id']>('inputs');
  const currentGallery = useMemo(
    () => GALLERY_TABS.find((t) => t.id === galleryTab) ?? GALLERY_TABS[0],
    [galleryTab],
  );

  if (pageId === 'overview') {
    return (
      <>
        <section className="hero-block">
          <p className="kicker">Waml v3.0 · FASM x86-64 Native Win32 Compiler</p>
          <h1>Build 25–47 KB native Windows apps with HTML-style markup and typed scripts.</h1>
          <p className="lead">
            Waml compiles <code>.waml</code> files straight into standalone Windows x86-64 PE64 executables, console
            tools, headless daemons, and SCM services with Common Controls v6, Per-Monitor DPI v2, and UTF-16LE Unicode.
            No Electron, no WebView2, no linker, and no runtime DLLs.
          </p>
          <div className="cta-row">
            <button type="button" className="btn-primary" onClick={() => onNavigate('get-started')}>
              Get started
            </button>
            <button type="button" className="btn-secondary" onClick={() => onNavigate('ref-controls')}>
              26 Controls reference
            </button>
            <button type="button" className="btn-secondary" onClick={() => onNavigate('ref-api')}>
              Standard library API
            </button>
          </div>
        </section>

        <section id="why-waml" className="doc-block">
          <h2>Why Waml: C Win32 vs Waml</h2>
          <p>
            Traditional Win32 programming in C requires ~120 lines of boilerplate (<code>WNDCLASSEXW</code>,{' '}
            <code>RegisterClassExW</code>, <code>CreateWindowExW</code>, message loop, <code>WndProc</code>, DPI
            manifest, and Unicode buffer sizing) just to display a button. Waml lowers declarative tags directly into
            hardened native x86-64 Win32 code.
          </p>
          <div className="figure-grid">
            <figure className="doc-figure">
              <img
                src="./images/waml-hero.png"
                alt="Hand-drawn comparison showing ~120 lines of C Win32 API boilerplate on the left versus 3 lines of Waml compiling to a 25 KB native app.exe on the right"
                width={1344}
                height={756}
              />
              <figcaption>
                Same native Win32 button with automatic Per-Monitor DPI v2, Common Controls v6, and UTF-16LE strings.
              </figcaption>
            </figure>
            <figure className="doc-figure">
              <img
                src="./images/binary-size.png"
                alt="Hand-drawn Hello World binary size chart comparing Electron (~150 MB), Tauri (~8 MB), and Waml (25 KB)"
                width={1344}
                height={756}
              />
              <figcaption>
                Standalone PE64 binary size across 35 built-in examples: <code>25,088–47,616 bytes</code>.
              </figcaption>
            </figure>
          </div>
        </section>

        <section id="explore-paths" className="doc-block">
          <h2>Explore by task</h2>
          <div className="route-grid">
            <button type="button" className="route-card" onClick={() => onNavigate('get-started')}>
              <span className="route-tag">Essentials</span>
              <strong>Get started in 5 minutes</strong>
              <span>Assemble waml.exe with FASM and compile your first auto-layout desktop app.</span>
            </button>
            <button type="button" className="route-card" onClick={() => onNavigate('guide-ui')}>
              <span className="route-tag">Guide</span>
              <strong>Native Win32 UI, Dialogs &amp; Dark Mode</strong>
              <span>Lifecycle hooks, modal &lt;dialog&gt;, reactive state, &lt;canvas&gt;, and single-EXE embed: assets.</span>
            </button>
            <button type="button" className="route-card" onClick={() => onNavigate('guide-system')}>
              <span className="route-tag">Guide</span>
              <strong>SQLite3, WinHTTP, FFI, Daemons &amp; UAC</strong>
              <span>Room-style winsqlite3.dll, TLS HTTP, RFC 8259 JSON, SCM services, and least-privilege UAC.</span>
            </button>
            <button type="button" className="route-card" onClick={() => onNavigate('ref-diagnostics')}>
              <span className="route-tag">Reference</span>
              <strong>Diagnostics (31 E / 9 W) &amp; VS Code</strong>
              <span>17-bit attribute schema checks (E0207), null safety (E0315/E0316), and --check --json IDE support.</span>
            </button>
          </div>
        </section>

        <section id="is-and-is-not" className="doc-block">
          <h2>What Waml is and is not</h2>
          <div className="two-col">
            <div className="card card-ok">
              <h3>What Waml is</h3>
              <ul>
                <li>A standalone compiled Windows x86-64 language emitting PE64 executables directly.</li>
                <li>26 native Win32 and Common Controls v6 widgets validated by a 17-bit compile-time schema.</li>
                <li>Equipped with static types, null safety (<code>T?</code>, <code>??</code>), SSE2 floats, structs, <code>defer</code>, threads, SQLite3, WinHTTP, and UAC.</li>
              </ul>
            </div>
            <div className="card card-err">
              <h3>What Waml is not</h3>
              <ul>
                <li>Not a web browser, Chromium bundle, WebView2 wrapper, or Electron packager.</li>
                <li>Not a compiler for arbitrary web HTML5/CSS, DOM APIs, React, or npm packages.</li>
                <li>Uses native Win32 coordinates, auto-layout tags, and <code>anchor</code>/<code>flex</code> instead of CSS.</li>
              </ul>
            </div>
          </div>
        </section>

        <section id="specs" className="doc-block">
          <h2>Verified v3.0 specifications</h2>
          <div className="specs-grid">
            {SPECS.map((s) => (
              <div key={s.label} className="spec-cell">
                <span className="spec-label">{s.label}</span>
                <strong className="spec-val">{s.value}</strong>
                <span className="spec-note">{s.note}</span>
              </div>
            ))}
          </div>
        </section>
      </>
    );
  }

  if (pageId === 'get-started') {
    return (
      <>
        <section id="prerequisites" className="doc-block">
          <h2>Prerequisites and installation</h2>
          <p>
            Waml runs on 64-bit Windows (Windows 10 / 11 recommended for Per-Monitor DPI v2, Windows 11 Dark Mode, and
            built-in <code>winsqlite3.dll</code>). You need <strong>FASM</strong> (Flat Assembler for Windows) only to
            assemble <code>waml.exe</code> from <code>src/</code>. Compiling <code>.waml</code> programs afterward
            requires no external toolchain or linker.
          </p>
          <CodeBlock label="PowerShell — Build waml.exe and run verification suite" code={SNIPPETS.build} />
          <Callout kind="tip" title="Checkpoint">
            After running <code>build.ps1</code>, verify that <code>waml.exe</code> (`242,176 bytes`) exists in the
            repository root and all 39 FASM unit tests and 35 example compilations pass under <code>--Werror</code>.
          </Callout>
        </section>

        <section id="first-app" className="doc-block">
          <h2>1. Build your first native window</h2>
          <p>
            A Waml GUI file pairs a <code>&lt;window&gt;</code> block declaring native Win32 controls with a{' '}
            <code>&lt;script&gt;</code> block handling events. Assigning <code>id=&quot;info&quot;</code> lets you update
            a control directly via <code>info.text = &quot;...&quot;</code> (compiled to <code>SetWindowTextW</code>).
          </p>
          <div className="split-two">
            <CodeBlock label="examples/hello.waml" code={SNIPPETS.hello} />
            <figure className="doc-figure">
              <img
                src="./images/window-hello.svg"
                alt="Native Windows 11 Win32 window rendered by examples/hello.waml with label, Say Hello button, Quit button, and MessageBoxW alert"
                width={540}
                height={250}
              />
              <figcaption>
                Compiles to <code>25,088 bytes</code> with Common Controls v6, DPI v2, and ASLR/DEP enabled.
              </figcaption>
            </figure>
          </div>
        </section>

        <section id="auto-layout" className="doc-block">
          <h2>2. Layout without pixel math</h2>
          <p>
            Coordinates (<code>x</code>, <code>y</code>, <code>w</code>, <code>h</code>) are optional. Omit them to
            stack controls vertically, group horizontal buttons inside <code>&lt;row&gt;</code>, and bind reactive{' '}
            <code>state</code> directly inside markup with <code>{'{{pct}}'}</code>.
          </p>
          <div className="split-two">
            <CodeBlock label="autolayout-reactive.waml" code={SNIPPETS.autolayout} />
            <figure className="doc-figure">
              <img
                src="./images/layout-autolayout.svg"
                alt="Coordinate-free Waml auto-layout window with label, input, horizontal button row, progress bar, and docked statusbar"
                width={560}
                height={320}
              />
              <figcaption>
                Supported layout containers: <code>&lt;row&gt;</code>, <code>&lt;col&gt;</code>, <code>&lt;div&gt;</code>,{' '}
                <code>&lt;section&gt;</code>, <code>&lt;form&gt;</code>, <code>&lt;header&gt;</code>,{' '}
                <code>&lt;footer&gt;</code>, and <code>&lt;br /&gt;</code>.
              </figcaption>
            </figure>
          </div>
        </section>

        <section id="interactive-todo" className="doc-block">
          <h2>3. Build an interactive To-Do app</h2>
          <p>
            Combine <code>resizable=&quot;true&quot;</code>, <code>flex=&quot;1&quot;</code>,{' '}
            <code>anchor=&quot;fill&quot;</code>, <code>&lt;listbox&gt;</code>, <code>ondblclick</code>,{' '}
            <code>confirm()</code>, and reactive <code>state count</code> in one standalone binary.
          </p>
          <div className="split-two">
            <figure className="doc-figure">
              <img
                src="./images/app-todo.svg"
                alt="Waml Tasks desktop application showing input, Add button, urgent checkbox, listbox, Remove Selected, Clear All, and statusbar"
                width={540}
                height={310}
              />
              <figcaption>
                Native <code>LISTBOX</code> and <code>msctls_statusbar32</code> reflowing atomically on resize via{' '}
                <code>DeferWindowPos</code>.
              </figcaption>
            </figure>
            <CodeBlock label="todo.waml" code={SNIPPETS.todo} />
          </div>
        </section>

        <section id="next-steps" className="doc-block">
          <h2>Next steps</h2>
          <div className="route-grid">
            <button type="button" className="route-card" onClick={() => onNavigate('guide-ui')}>
              <span className="route-tag">Guide</span>
              <strong>Win32 UI, Modal Dialogs &amp; Dark Mode</strong>
              <span>Explore lifecycle hooks, shortcuts, reactive bindings, and &lt;canvas&gt;.</span>
            </button>
            <button type="button" className="route-card" onClick={() => onNavigate('guide-language')}>
              <span className="route-tag">Guide</span>
              <strong>Static Types, Structs &amp; Defer</strong>
              <span>Learn non-null defaults, SSE2 floats, nominal structs, and LIFO defer.</span>
            </button>
          </div>
        </section>
      </>
    );
  }

  if (pageId === 'architecture') {
    return (
      <>
        <section id="pipeline" className="doc-block">
          <h2>Four-phase single-pass pipeline</h2>
          <p>
            <code>src/waml.asm</code> compiles source code to a finished PE32+ executable in four sequential phases with
            zero intermediate object files or external linkers:
          </p>
          <figure className="doc-figure">
            <img
              src="./images/compiler-pipeline.png"
              alt="Hand-drawn Waml compilation pipeline showing 1. Markup (26 controls), 2. Codegen (types and fold), 3. Analyze (tree-shake), 4. PE64 Emit (155 Win32 APIs), and the 5 PE64 sections .text, .rdata, .data, .rsrc, .reloc"
              width={1344}
              height={756}
            />
            <figcaption>Single-pass compilation from .waml source to 5-section hardened PE64 executable.</figcaption>
          </figure>
          <ol className="num-list">
            <li>
              <strong>Markup &amp; schema pass (<code>src/html_parser.inc</code>):</strong> strips optional UTF-8 BOM,
              parses root tags and 26 UI controls, validates every attribute against the 17-bit{' '}
              <code>ctrl_attr_caps</code> bitmask (<code>E0207</code>), stages <code>embed:</code> assets (up to 16
              files / 2 MB), captures <code>{'{{var}}'}</code> bindings, and runs optional auto-layout.
            </li>
            <li>
              <strong>Script codegen &amp; inline optimizer (<code>src/lexer.inc</code>, <code>src/parser.inc</code>,{' '}
              <code>src/codegen.inc</code>):</strong> lexes with 40-byte source-span tokens, enforces static types and
              null safety, folds constant expressions, emits RIP-relative x86-64 directly into <code>text_buf</code>,
              and records 8-byte <code>(text_off, line)</code> entries for crash traces.
            </li>
            <li>
              <strong>Static analysis &amp; Debray tree-shaking (<code>src/diag.inc</code>,{' '}
              <code>src/runtime.inc</code>):</strong> checks undefined functions, unused bindings, out-of-bounds
              controls, shadowing, and <code>W0110</code>, emits <code>--check --json</code> if requested, and inspects{' '}
              <code>rt_used[0..255]</code> to include only referenced subsystems.
            </li>
            <li>
              <strong>PE64 emission &amp; fixups (<code>src/pe_emit.inc</code>):</strong> generates the 155-API IAT,
              patches all RIP-relative <code>FIX_*</code> targets, writes the 3-level numeric <code>.rsrc</code> tree
              (<code>3, 10, 14, 16, 24</code>), writes <code>.reloc</code>, and computes the RFC 1071 PE32+ CheckSum.
            </li>
          </ol>
        </section>

        <section id="what-you-ship" className="doc-block">
          <h2>No runtime layers: straight to Win32</h2>
          <p>
            Unlike HTML-to-desktop bundlers that ship Chromium, V8, and an IPC bridge beside every utility, a Waml
            executable calls Windows system DLLs directly from native x86-64 machine code.
          </p>
          <figure className="doc-figure">
            <img
              src="./images/what-you-ship.png"
              alt="Hand-drawn stack comparison showing a 5-layer HTML desktop stack (Your App, JS Runtime V8, Browser Engine, IPC Bridge, Windows OS) versus Waml's 2-layer stack (Your App .exe straight to Windows OS)"
              width={1344}
              height={756}
            />
            <figcaption>Direct x86-64 machine code to Windows OS APIs — no embedded browser or IPC layer.</figcaption>
          </figure>
        </section>

        <section id="optimizations" className="doc-block">
          <h2>Inline optimizations and Debray compaction</h2>
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Pass</th>
                  <th>Source</th>
                  <th>Transformation</th>
                </tr>
              </thead>
              <tbody>
                <tr>
                  <td>Constant folding</td>
                  <td><code>src/parser.inc</code></td>
                  <td>Folds integer <code>+ - * / %</code>, unary <code>-</code>, and <code>!</code> into a single <code>mov rax, imm</code>.</td>
                </tr>
                <tr>
                  <td>Algebraic strength reduction</td>
                  <td><code>src/parser.inc</code></td>
                  <td>Eliminates <code>x+0</code>, <code>x-0</code>, <code>x*1</code> (0 bytes); lowers <code>x*0</code> to <code>xor eax, eax</code>, power-of-2 multiply to <code>shl rax, k</code>, and <code>x +/- imm32</code> without stack spills.</td>
                </tr>
                <tr>
                  <td>McKeeman peephole</td>
                  <td><code>src/codegen.inc</code></td>
                  <td>Tracks the latest local store (<code>peep_rbp_*</code>) to elide redundant reloads, forward registers, and skip self-moves.</td>
                </tr>
                <tr>
                  <td>Debray tree-shaking</td>
                  <td><code>src/runtime.inc</code></td>
                  <td>Marks <code>rt_used[id]</code> per call/LEA; unused runtimes (<code>db</code>, <code>http</code>, <code>json</code>, <code>gfx</code>, <code>float</code>, <code>task</code>, <code>arena</code>, <code>os</code>, <code>dialog</code>, <code>uac</code>, <code>daemon</code>) emit 0 bytes.</td>
                </tr>
              </tbody>
            </table>
          </div>
        </section>

        <section id="pe64-layout" className="doc-block">
          <h2>Emitted PE32+ sections and security flags</h2>
          <p>
            Every executable uses 512-byte file alignment, 4096-byte section alignment,{' '}
            <code>DllCharacteristics = 0x8160</code> (<code>HIGH_ENTROPY_VA</code>, <code>DYNAMIC_BASE</code>,{' '}
            <code>NX_COMPAT</code>, <code>TERMINAL_SERVER_AWARE</code>), read-only <code>.rdata</code>, base{' '}
            <code>.reloc</code> for 64-bit ASLR, and an RFC 1071 <code>OptionalHeader.CheckSum</code>.
          </p>
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Section</th>
                  <th>Flags</th>
                  <th>Contents</th>
                </tr>
              </thead>
              <tbody>
                <tr><td><code>.text</code></td><td><code>RX 0x60000020</code></td><td>User functions, event handlers, Win32 glue, and active runtime routines.</td></tr>
                <tr><td><code>.rdata</code></td><td><code>RO 0x40000040</code></td><td>UTF-8 string literals, 8-byte PC-to-line crash table, IDT/ILT/IAT.</td></tr>
                <tr><td><code>.data</code></td><td><code>RW 0xC0000040</code></td><td>Fixed runtime globals (<code>0..78663</code>), <code>G_CTRL_TABLE</code>, wide ring, user globals (<code>&gt;= 78664</code>).</td></tr>
                <tr><td><code>.rsrc</code></td><td><code>RO 0x40000040</code></td><td><code>RT_ICON</code> (3), <code>RT_RCDATA</code> (10, <code>embed:</code>), <code>RT_GROUP_ICON</code> (14), <code>RT_VERSION</code> (16), <code>RT_MANIFEST</code> (24).</td></tr>
                <tr><td><code>.reloc</code></td><td><code>RD 0x42000040</code></td><td>Base relocation directory for 64-bit ASLR.</td></tr>
              </tbody>
            </table>
          </div>
        </section>

        <section id="iat-imports" className="doc-block">
          <h2>155 Win32 APIs and dynamic DLL loading</h2>
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>System DLL</th>
                  <th>Imported APIs</th>
                  <th>Primary Role</th>
                </tr>
              </thead>
              <tbody>
                <tr><td><code>kernel32.dll</code></td><td>55</td><td>Heap, TLS, <code>CreateThread</code>, <code>CreateProcessW</code>, pipes, <code>FindResourceA</code>, VEH, UTF-8/UTF-16 conversion.</td></tr>
                <tr><td><code>user32.dll</code></td><td>55</td><td>Unicode <code>*W</code> windows, <code>IsDialogMessageW</code>, accelerators, <code>DeferWindowPos</code>, clipboard, menus, paint.</td></tr>
                <tr><td><code>gdi32.dll</code></td><td>18</td><td>ClearType fonts, brushes, pens, double-buffered <code>CreateCompatibleDC</code>/<code>BitBlt</code>.</td></tr>
                <tr><td><code>advapi32.dll</code></td><td>10</td><td>UAC <code>TokenElevation</code> inspection and Windows SCM service registration.</td></tr>
                <tr><td><code>shell32.dll</code></td><td>9</td><td><code>ShellExecuteW</code>, tray icons, drag-and-drop (<code>DragQueryFileW</code>), <code>CommandLineToArgvW</code>.</td></tr>
                <tr><td><code>comdlg32.dll</code></td><td>5</td><td>Open/save file, color, font, and print common dialogs.</td></tr>
                <tr><td><code>ole32.dll</code></td><td>2</td><td><code>CoTaskMemFree</code> and <code>CreateStreamOnHGlobal</code> (for <code>embed:</code> GDI+ streams).</td></tr>
                <tr><td><code>comctl32.dll</code></td><td>1</td><td><code>InitCommonControlsEx</code> (<code>ICC_* 0xFFFF</code>).</td></tr>
              </tbody>
            </table>
          </div>
          <Callout kind="note">
            Optional DLLs (<code>winsqlite3.dll</code>, <code>winhttp.dll</code>, <code>gdiplus.dll</code>,{' '}
            <code>dwmapi.dll</code>, <code>uxtheme.dll</code>) are loaded on demand via <code>LoadLibraryA</code> +{' '}
            <code>GetProcAddress</code> only when those subsystems are called.
          </Callout>
        </section>

        <section id="source-map" className="doc-block">
          <h2>Compiler source file map</h2>
          <p>
            The compiler consists of 24 FASM assembly files in <code>src/</code>: entry point (<code>waml.asm</code>),
            constants (<code>defs.inc</code>), markup parser (<code>html_parser.inc</code>), lexer (<code>lexer.inc</code>),
            recursive-descent parser &amp; bindings (<code>parser.inc</code>, <code>struct_canvas_parser.inc</code>,{' '}
            <code>json_http_parser.inc</code>, <code>task_arena_parser.inc</code>, <code>os_gfx_parser.inc</code>,{' '}
            <code>db_parser.inc</code>), encoder &amp; peephole (<code>codegen.inc</code>), diagnostic/JSON engine (
            <code>diag.inc</code>), PE64 emitter (<code>pe_emit.inc</code>), and modular tree-shaken runtimes (
            <code>runtime.inc</code>, <code>map_runtime.inc</code>, <code>str_runtime.inc</code>,{' '}
            <code>json_runtime.inc</code>, <code>http_runtime.inc</code>, <code>task_runtime.inc</code>,{' '}
            <code>arena_runtime.inc</code>, <code>os_runtime.inc</code>, <code>gfx_runtime.inc</code>,{' '}
            <code>float_runtime.inc</code>, <code>db_runtime.inc</code>).
          </p>
        </section>
      </>
    );
  }

  if (pageId === 'guide-ui') {
    return (
      <>
        <section id="lifecycle-hooks" className="doc-block">
          <h2>Window lifecycle hooks and events</h2>
          <p>
            Declare desktop lifecycle handlers directly on <code>&lt;window&gt;</code>. Unused hooks emit zero dispatch
            instructions in <code>RT_WNDPROC</code>.
          </p>
          <CodeBlock label="lifecycle-menus-drop.waml" code={SNIPPETS.lifecycle} />
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Hook</th>
                  <th>Win32 Message</th>
                  <th>Behavior / Event Fields</th>
                </tr>
              </thead>
              <tbody>
                <tr><td><code>onload</code></td><td>After control init + initial <code>RT_SYNC_BINDINGS</code></td><td>Runs once before <code>ShowWindow</code>.</td></tr>
                <tr><td><code>onclose</code></td><td><code>WM_CLOSE</code></td><td>Veto close via <code>event.preventDefault()</code> or returning <code>false</code>.</td></tr>
                <tr><td><code>onunload</code></td><td><code>WM_DESTROY</code></td><td>Runs after killing all active <code>&lt;timer&gt;</code> handles via <code>KillTimer</code>.</td></tr>
                <tr><td><code>onresize</code></td><td><code>WM_SIZE</code></td><td>Exposes physical client size in <code>event.width</code> and <code>event.height</code>.</td></tr>
                <tr><td><code>onkeydown</code></td><td><code>WM_KEYDOWN</code></td><td>Exposes <code>event.key</code> (<code>VK_*</code>), <code>event.ctrl</code>, <code>event.shift</code>, <code>event.alt</code>.</td></tr>
                <tr><td><code>onfocus</code> / <code>onblur</code></td><td><code>WM_SETFOCUS</code> / <code>WM_KILLFOCUS</code></td><td>Window activation and deactivation hooks.</td></tr>
                <tr><td><code>ondrop</code></td><td><code>WM_DROPFILES</code></td><td>Calls <code>DragAcceptFiles</code> only when declared; exposes UTF-8 dropped path in <code>event.file</code>.</td></tr>
              </tbody>
            </table>
          </div>
        </section>

        <section id="visual-gallery" className="doc-block">
          <h2>Visual component gallery</h2>
          <p>Inspect native Win32 widget previews alongside verified Waml markup and script code.</p>
          <div className="chip-row" role="tablist" aria-label="Component preview categories">
            {GALLERY_TABS.map((tab) => (
              <button
                key={tab.id}
                type="button"
                role="tab"
                aria-selected={galleryTab === tab.id}
                className={`filter-btn ${galleryTab === tab.id ? 'active' : ''}`}
                onClick={() => setGalleryTab(tab.id)}
              >
                {tab.label}
              </button>
            ))}
          </div>
          <div className="gallery-panel" role="tabpanel">
            <h3>{currentGallery.title}</h3>
            <p className="muted">{currentGallery.summary}</p>
            <div className="split-two">
              <div>
                <figure className="doc-figure">
                  <img src={currentGallery.image} alt={currentGallery.imageAlt} width={560} height={300} />
                  <figcaption>{currentGallery.caption}</figcaption>
                </figure>
                <Callout kind="tip" title="Implementation notes">
                  <ul className="compact-list">
                    {currentGallery.tips.map((t) => (
                      <li key={t}>{t}</li>
                    ))}
                  </ul>
                </Callout>
              </div>
              <CodeBlock label={currentGallery.codeLabel} code={currentGallery.code} />
            </div>
          </div>
        </section>

        <section id="forms-and-nav" className="doc-block">
          <h2>Form attributes and keyboard Tab navigation</h2>
          <ul>
            <li><code>placeholder=&quot;...&quot;</code> emits <code>EM_SETCUEBANNER</code> on <code>&lt;input&gt;</code> and <code>&lt;password&gt;</code>.</li>
            <li><code>disabled</code> emits <code>EnableWindow(hwnd, FALSE)</code> on interactive controls.</li>
            <li><code>readonly</code> emits <code>EM_SETREADONLY</code> on <code>&lt;input&gt;</code>, <code>&lt;password&gt;</code>, and <code>&lt;textarea&gt;</code>.</li>
            <li>All interactive controls include <code>WS_TABSTOP</code>, and both main and modal <code>&lt;dialog&gt;</code> message loops run through <code>IsDialogMessageW</code> for native Tab, Shift+Tab, Enter, and Esc navigation.</li>
          </ul>
        </section>

        <section id="layout-anchoring" className="doc-block">
          <h2>Auto-layout and responsive anchor/flex resizing</h2>
          <p>
            Windows default to fixed size; opt into resizing with <code>resizable=&quot;true&quot;</code>. Attach{' '}
            <code>anchor=&quot;fill&quot;</code>, <code>anchor=&quot;stretch&quot;</code>,{' '}
            <code>anchor=&quot;bottom,right&quot;</code>, or <code>flex=&quot;1&quot;</code> to child controls to
            generate atomic flicker-free <code>BeginDeferWindowPos</code> / <code>DeferWindowPos</code> /{' '}
            <code>EndDeferWindowPos</code> reflow on <code>WM_SIZE</code>.
          </p>
        </section>

        <section id="menus-accel" className="doc-block">
          <h2>Menus, context menus, and native accelerators</h2>
          <p>
            <code>&lt;item title=&quot;Save&quot; shortcut=&quot;Ctrl+S&quot; onclick=&quot;saveDoc()&quot; /&gt;</code>{' '}
            compiles directly to a Win32 <code>ACCEL</code> table (<code>CreateAcceleratorTableW</code> /{' '}
            <code>TranslateAcceleratorW</code>) and appends <code>\tCtrl+S</code> to the menu caption automatically.{' '}
            <code>&lt;contextmenu&gt;</code> opens via <code>TrackPopupMenuEx</code> on right-click (
            <code>WM_CONTEXTMENU</code>) and system tray right-click.
          </p>
        </section>

        <section id="modal-dialogs" className="doc-block">
          <h2>Modal &lt;dialog&gt; sub-windows</h2>
          <p>
            Declare custom multi-control modal dialogs alongside <code>&lt;window&gt;</code>. Calling{' '}
            <code>prefsDlg.open()</code> disables the owner window, opens a centered DPI-scaled{' '}
            <code>WamlDlgClass</code> window with full auto-layout and nested <code>IsDialogMessageW</code> handling,
            and restores focus when <code>prefsDlg.close()</code> runs.
          </p>
          <CodeBlock label="modal-dialog-and-state.waml" code={SNIPPETS.dialogAndState} />
        </section>

        <section id="reactive-state" className="doc-block">
          <h2>Reactive state and {'{{...}}'} bindings</h2>
          <p>
            Mark reactive globals with <code>state</code> and interpolate them in markup captions or{' '}
            <code>value={'{{var}}'}</code>. The compiler emits one static <code>RT_SYNC_BINDINGS()</code> routine that
            updates bound Win32 controls directly (with NULL-HWND guards for closed dialogs) after every mutation — zero
            virtual DOM or diffing overhead. Undefined names inside <code>{'{{...}}'}</code> fail with{' '}
            <code>E0301</code>.
          </p>
        </section>

        <section id="dark-canvas-embed" className="doc-block">
          <h2>Windows 11 Dark Mode, &lt;canvas&gt;, &lt;img&gt;, and embed:</h2>
          <ul>
            <li>
              <strong>Dark Mode (<code>theme=&quot;dark&quot;</code>):</strong> calls{' '}
              <code>DwmSetWindowAttribute(DWMWA_USE_IMMERSIVE_DARK_MODE=20)</code>, applies{' '}
              <code>SetWindowTheme(L&quot;DarkMode_Explorer&quot;)</code>, and paints <code>#202020</code> /{' '}
              <code>#2D2D2D</code> surfaces via <code>WM_ERASEBKGND</code> and <code>WM_CTLCOLOR*</code>.
            </li>
            <li>
              <strong>Double-buffered <code>&lt;canvas&gt;</code>:</strong> exposes <code>.clear</code>,{' '}
              <code>.fillRect</code>, <code>.drawRect</code>, <code>.drawLine</code>, <code>.fillCircle</code>,{' '}
              <code>.drawText</code>, and <code>.drawImage</code> backed by an off-screen <code>HBITMAP</code> blitted
              atomically on <code>WM_PAINT</code>.
            </li>
            <li>
              <strong>Single-EXE <code>embed:</code> assets:</strong> prefix paths with <code>embed:</code> in{' '}
              <code>&lt;img src=&quot;embed:logo.png&quot; /&gt;</code> or <code>cv.drawImage(..., &quot;embed:logo.png&quot;)</code>{' '}
              to pack asset bytes into <code>.rsrc</code> <code>RT_RCDATA</code> (IDs <code>101..116</code>, max 16
              files / 2 MB) and load via <code>CreateStreamOnHGlobal</code> + <code>GdipLoadImageFromStream</code>.
            </li>
          </ul>
        </section>
      </>
    );
  }

  if (pageId === 'guide-language') {
    return (
      <>
        <section id="bindings" className="doc-block">
          <h2>Variables, constants, and reactive state</h2>
          <p>
            Waml supports <code>let</code>, <code>var</code> (alias), compile-time immutable <code>const</code> (
            <code>E0302</code> on reassignment), and reactive global <code>state</code> bindings that automatically call{' '}
            <code>RT_SYNC_BINDINGS()</code> after every mutation inside a function or event handler.
          </p>
        </section>

        <section id="types-null" className="doc-block">
          <h2>Static types and compile-time null safety</h2>
          <p>
            Supported types: <code>int</code> (64-bit signed), <code>float</code> (SSE2 binary64),{' '}
            <code>string</code> (UTF-8), <code>bool</code>, <code>array</code>, typed <code>T[]</code> /{' '}
            <code>Task[]</code>, FNV-1a <code>map</code>, raw <code>ptr</code>, and nominal <code>struct</code>. All
            types are non-nullable by default:
          </p>
          <ul>
            <li>Assigning <code>null</code> to a non-nullable binding fails at compile time (<code>E0315</code>).</li>
            <li>Using a nullable <code>T?</code> value without <code>??</code> unwrapping fails at compile time (<code>E0316</code>).</li>
          </ul>
          <CodeBlock label="types-structs-defer-modules.waml" code={SNIPPETS.langTypes} />
        </section>

        <section id="floats-math" className="doc-block">
          <h2>SSE2 binary64 floats and Math.*</h2>
          <p>
            <code>float</code> / <code>f64</code> / <code>double</code> lower to native x86-64 SSE2 scalar instructions (
            <code>addsd</code>, <code>subsd</code>, <code>mulsd</code>, <code>divsd</code>, <code>ucomisd</code>,{' '}
            <code>sqrtsd</code>) with automatic <code>int</code>→<code>float</code> widening via <code>cvtsi2sd</code>.
            Includes <code>Float(x)</code>, <code>Math.sqrt</code>, <code>abs</code>, <code>floor</code>,{' '}
            <code>ceil</code>, <code>round</code>, <code>sin</code>, <code>cos</code>, and JSON float serialization
            (tag <code>8</code>).
          </p>
        </section>

        <section id="structs-arrays" className="doc-block">
          <h2>Nominal structs and typed Task[] arrays</h2>
          <p>
            Nominal <code>struct</code> declarations check constructor arity (<code>E0304</code>), per-field types (
            <code>E0313</code>), and field names (<code>E0305</code> with struct-scoped Levenshtein suggestions) at
            compile time, lowering reads and writes to single O(1) <code>[reg + offset]</code> instructions. Typed
            arrays (<code>Task[]</code>, <code>string[]</code>) preserve element types through indexing and{' '}
            <code>for..of</code> loops.
          </p>
        </section>

        <section id="control-flow" className="doc-block">
          <h2>Loops: while, for, for..of, break, and continue</h2>
          <p>
            Supports <code>if</code>/<code>else if</code>/<code>else</code>, <code>while</code>,{' '}
            <code>for (init; cond; step)</code>, and <code>for (let item of arr)</code> across up to 32 nested loops.{' '}
            <code>continue</code> in <code>for</code> and <code>for..of</code> jumps directly to the step/index
            increment so counters never stall; using <code>break</code> or <code>continue</code> outside a loop fails
            with <code>E0317</code>.
          </p>
        </section>

        <section id="defer" className="doc-block">
          <h2>Scoped LIFO defer cleanups</h2>
          <p>
            <code>defer stmt;</code> and <code>defer {'{ ... }'}</code> run in strict LIFO order before every early{' '}
            <code>return</code> and function/handler exit while preserving the already-evaluated return value. Top-level{' '}
            <code>defer</code>, nested <code>defer</code>, or <code>return</code> inside <code>defer</code> fail with{' '}
            <code>E0318</code>.
          </p>
        </section>

        <section id="modules-collections" className="doc-block">
          <h2>Modules, arrays, and FNV-1a maps</h2>
          <p>
            Import reusable modules via <code>import &quot;math_mod.waml&quot; as math;</code> or{' '}
            <code>&lt;import src=&quot;math_mod.waml&quot; as=&quot;math&quot; /&gt;</code> (up to 128 deduplicated
            modules / 2 MB). Errors inside imported modules point to the module’s own filename and line. Strings stored
            in arrays or maps are heap-duplicated (<code>RT_STR_DUP</code>) so scratch buffers never alias stored values.
          </p>
        </section>
      </>
    );
  }

  if (pageId === 'guide-runtime') {
    return (
      <>
        <section id="memory-tiers" className="doc-block">
          <h2>Four-tier deterministic memory model</h2>
          <p>
            Waml ships no garbage collector and no runtime DLL. Generated x86-64 binaries combine four deterministic
            storage tiers:
          </p>
          <figure className="doc-figure">
            <img
              src="./images/runtime-memory-model.png"
              alt="Hand-drawn Waml Memory and Threads diagram showing UI Thread (64 KB TLS Arena, Scope Drops, Win32 HWND) communicating with Worker Thread (Own TLS Arena, No HWND Access, Escape Promote) via task.run and WM_APP+1 over Shared Heap (FNV-1a Map, Structs, Strings)"
              width={1344}
              height={756}
            />
            <figcaption>Thread-local 64 KB Hanson arenas, Perceus scope drops, Tofte-Talpin promotion, and actor UI marshaling.</figcaption>
          </figure>
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Storage Tier</th>
                  <th>Backing Allocator</th>
                  <th>Lifetime</th>
                </tr>
              </thead>
              <tbody>
                <tr><td>Thread-local 64 KB Hanson arena</td><td><code>TlsAlloc</code> + 64 KB <code>HeapAlloc</code> slabs</td><td>Reset per daemon tick, worker exit, or <code>arena.reset()</code>.</td></tr>
                <tr><td>Perceus-managed <code>string</code></td><td><code>G_HEAP</code> (<code>RT_STR_DUP</code> / <code>RT_STR_FREE</code>)</td><td>Variable scope / reassignment (<code>mem.liveStrings()</code>).</td></tr>
                <tr><td>Containers &amp; structs</td><td><code>G_HEAP</code></td><td>Process lifetime or explicit <code>mem.freeArr</code> / <code>mem.freeMap</code> / <code>mem.free</code>.</td></tr>
                <tr><td>UTF-16LE Win32 bridge</td><td>4x 8 KB static ring + dynamic <code>HeapAlloc</code> spillover</td><td>Single Win32 <code>*W</code> call (<code>RT_WIDE_FREE_IF_HEAP</code>).</td></tr>
              </tbody>
            </table>
          </div>
        </section>

        <section id="tls-arenas" className="doc-block">
          <h2>Hoard/TLS 64 KB Hanson arenas</h2>
          <p>
            At startup, <code>RT_INIT_RUNTIME</code> allocates one OS TLS slot (<code>G_ARENA_TLS_IDX</code>). Each
            thread lazily allocates its own <code>ARENA_CTX</code> and chains 64 KB 8-byte-aligned bump-pointer slabs
            with zero cross-thread locks or false sharing. Inspect or rewind manually via <code>arena.reset()</code>,{' '}
            <code>arena.used()</code>, <code>arena.slabs()</code>, and <code>arena.resets()</code>.
          </p>
        </section>

        <section id="perceus-escape" className="doc-block">
          <h2>Perceus local drops and Tofte-Talpin escape promotion</h2>
          <ul>
            <li>Before every <code>return</code> and function epilogue, <code>emit_drop_locals</code> frees non-parameter local <code>string</code> slots; returning a local string copies it into the active thread’s arena first.</li>
            <li>When a worker thread exits (<code>RT_TASK_TRAMPOLINE</code>), <code>RT_ARENA_THREAD_CLEANUP(ret)</code> checks whether <code>ret</code> points inside any worker slab and promotes it to <code>G_HEAP</code> via <code>RT_STR_DUP</code> before freeing all worker slabs.</li>
          </ul>
        </section>

        <section id="hash-map" className="doc-block">
          <h2>O(1) FNV-1a resizing hash map</h2>
          <p>
            <code>src/map_runtime.inc</code> implements a 64-bit FNV-1a open-addressed hash table with 32-byte buckets
            (<code>key_ptr</code>, <code>val64</code>, <code>hash</code>, <code>val_tag</code>, <code>state</code>),
            tombstone deletion, heap-owned keys/strings, and automatic 2x growth at 70% load factor.
          </p>
        </section>

        <section id="worker-threads" className="doc-block">
          <h2>Background threads and WM_APP+1 UI marshaling</h2>
          <p>
            Blocking work runs on native Win32 threads (<code>CreateThread</code>) while keeping Win32{' '}
            <code>HWND</code> mutations strictly on the UI thread via <code>PostMessageW(G_HWND, WM_APP + 1, taskPtr, 0)</code>:
          </p>
          <CodeBlock label="actor-threads.waml" code={SNIPPETS.runtimeThreads} />
        </section>

        <section id="crash-traces" className="doc-block">
          <h2>ASLR-safe VEH PC-to-line crash reporting</h2>
          <p>
            Every emitted executable registers <code>RT_CRASH_HANDLER</code> via{' '}
            <code>AddVectoredExceptionHandler(1, ...)</code>. On fatal faults (<code>ExceptionCode &gt;= 0xC0000000</code>),
            it computes the ASLR-relocated <code>.text</code> base via a RIP-relative <code>FIX_TEXT(0)</code> anchor,
            walks <code>CONTEXT.Rip</code> → <code>[Rsp]</code> → up to 4 <code>[Rbp+8]</code> frames into user code,
            maps the offset through the embedded 8-byte <code>.rdata</code> line table, and prints{' '}
            <code>waml crash: exception 0xC0000005 at tier2_crash_test.waml:6</code> (stdout on CLI or{' '}
            <code>MB_ICONERROR</code> dialog on GUI) without PDB files or <code>dbghelp.dll</code>.
          </p>
        </section>
      </>
    );
  }

  // guide-system
  return (
    <>
      <section id="one-exe" className="doc-block">
        <h2>Single-executable system stack</h2>
        <p>
          Every system subsystem below is tree-shaken at compile time — unused modules add 0 bytes to your executable.
        </p>
        <figure className="doc-figure">
          <img
            src="./images/one-exe.png"
            alt="Hand-drawn hub diagram showing app.exe (25-47 KB) connected to SQLite3, HTTP + TLS, JSON, Dark Mode, Daemons + UAC, and Threads with zero npm and zero DLLs"
            width={1344}
            height={756}
          />
          <figcaption>Built-in Windows system capabilities packaged into a single standalone PE64 executable.</figcaption>
        </figure>
      </section>

      <section id="sqlite" className="doc-block">
        <h2>Room-style embedded SQLite3 (db.*)</h2>
        <p>
          Binds Windows’ built-in <code>winsqlite3.dll</code> with WAL mode, foreign keys,{' '}
          <code>PRAGMA user_version</code> migrations, ACID transactions, prepared statements, and type-tagged{' '}
          <code>db.insert(table, rowMap)</code> parameter binding (integers bind via <code>sqlite3_bind_int64</code>,
          strings via <code>sqlite3_bind_text</code>, floats via <code>sqlite3_bind_double</code>).
        </p>
        <CodeBlock label="sqlite-room-demo.waml" code={SNIPPETS.sqlite} />
      </section>

      <section id="http-json" className="doc-block">
        <h2>WinHTTP TLS client and RFC 8259 JSON</h2>
        <p>
          <code>http.*</code> loads <code>winhttp.dll</code> on demand with automatic TLS (
          <code>WINHTTP_FLAG_SECURE</code>) and dynamic response buffers; <code>json.*</code> provides strict RFC 8259
          parsing, depth/escape validation, typed getters (including <code>json.getFloat</code>), and arena-backed{' '}
          <code>json.stringify()</code>.
        </p>
        <CodeBlock label="http-json-demo.waml" code={SNIPPETS.httpJson} />
      </section>

      <section id="os-essentials" className="doc-block">
        <h2>OS essentials: env, fs, clipboard, and process</h2>
        <p>
          Tree-shaken in <code>src/os_runtime.inc</code>: <code>env.args()</code> (<code>string[]</code>),{' '}
          <code>env.get(name)</code>, <code>fs.exists</code>/<code>isDir</code>/<code>mkdir</code>/<code>remove</code>/
          <code>listDir</code>/<code>read</code>/<code>write</code>, <code>clipboard.set</code>/<code>get</code> (
          <code>CF_UNICODETEXT</code>), and hidden piped <code>process.run(cmd)</code> /{' '}
          <code>process.exitCode()</code>.
        </p>
      </section>

      <section id="dialogs-ffi" className="doc-block">
        <h2>16 native Windows dialogs and C FFI</h2>
        <div className="split-two">
          <figure className="doc-figure">
            <img
              src="./images/dialogs-suite.svg"
              alt="Preview of Waml native Win32 dialogs including prompt, confirmCancel, openFile, saveFile, pickFolder, pickColor, and pickFont"
              width={560}
              height={220}
            />
            <figcaption>
              16 built-in dialogs plus compile-time checked <code>extern</code> trampolines (up to 8 Windows x64 ABI
              arguments) and dynamic <code>ffi.*</code>.
            </figcaption>
          </figure>
          <CodeBlock label="dialogs-and-extern-ffi.waml" code={SNIPPETS.ffi} />
        </div>
      </section>

      <section id="daemons-uac" className="doc-block">
        <h2>Headless daemons, SCM services, and least-privilege UAC</h2>
        <p>
          <code>&lt;daemon&gt;</code> and <code>&lt;service&gt;</code> compile headless GUI-subsystem binaries with{' '}
          <code>onstart</code> → <code>ontick</code> → <code>onstop</code> lifecycle hooks, automatic per-tick{' '}
          <code>arena.reset()</code>, single-instance named mutexes, tray icons/toasts, and{' '}
          <code>FILE_APPEND_DATA</code> logging. Apps default to least-privilege <code>asInvoker</code> (static{' '}
          <code>uac=&quot;admin&quot;</code> emits warning <code>W0110</code>) with native <code>&lt;button shield&gt;</code>{' '}
          and on-demand <code>uac.elevate()</code>.
        </p>
        <div className="split-two">
          <CodeBlock label="uac-service-tool.waml" code={SNIPPETS.daemonUac} />
          <figure className="doc-figure">
            <img
              src="./images/uac-shield-daemon.svg"
              alt="Waml UAC and Service Manager showing asInvoker least-privilege status, native UAC shield buttons, and Windows tray notification"
              width={560}
              height={270}
            />
            <figcaption>Explicit BCM_SETSHIELD elevation cues paired with on-demand uac.elevate().</figcaption>
          </figure>
        </div>
      </section>
    </>
  );
}
