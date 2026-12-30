import { useMemo, useState } from 'react';
import { Callout } from '../components/Callout';
import { CodeBlock } from '../components/CodeBlock';
import { COOKBOOK_EXAMPLES } from '../data/cookbook';
import { GALLERY_TABS, SPECS } from '../data/site';
import { SNIPPETS } from '../data/troubleshooting';
import type { CookbookExample, GalleryTab, PageId } from '../types';

interface GuideProps {
  pageId: PageId;
  onNavigate: (pageId: PageId, anchor?: string) => void;
}

export function GuidePages({ pageId, onNavigate }: GuideProps) {
  const [galleryTab, setGalleryTab] = useState<GalleryTab['id']>('inputs');
  const [cookbookCat, setCookbookCat] = useState<'all' | CookbookExample['category']>('all');

  const currentGallery = useMemo(
    () => GALLERY_TABS.find((t) => t.id === galleryTab) ?? GALLERY_TABS[0],
    [galleryTab],
  );

  const filteredCookbook = useMemo(
    () => (cookbookCat === 'all' ? COOKBOOK_EXAMPLES : COOKBOOK_EXAMPLES.filter((e) => e.category === cookbookCat)),
    [cookbookCat],
  );

  if (pageId === 'overview') {
    return (
      <>
        <section className="hero-block">
          <p className="kicker">Waml v3.0 · Native Windows Programming Language</p>
          <h1>Build fast, tiny Windows apps with HTML-like tags and typed JS.</h1>
          <p className="lead">
            Waml turns readable <code>.waml</code> files into standalone 25–47 KB Windows executables — desktop GUIs,
            CLI utilities, system-tray daemons, and Windows services — with Dark Mode, SQLite, HTTPS, JSON, and
            background threads built right in. Zero Electron, zero WebView2, zero runtime DLLs to ship.
          </p>
          <div className="cta-row">
            <button type="button" className="btn-primary" onClick={() => onNavigate('get-started')}>
              Download &amp; Install
            </button>
            <button type="button" className="btn-secondary" onClick={() => onNavigate('examples')}>
              Examples Cookbook
            </button>
            <button type="button" className="btn-secondary" onClick={() => onNavigate('ref-api')}>
              Standard Library API
            </button>
          </div>
        </section>

        <section id="why-waml" className="doc-block">
          <h2>Why developers use Waml</h2>
          <p>
            Writing a native Windows desktop app in raw C takes ~120 lines of window registration and message-loop
            boilerplate. Shipping a web wrapper bundles a ~150 MB browser. Waml gives you clean declarative markup and
            familiar scripting while producing a single native <code>.exe</code>.
          </p>
          <div className="figure-grid">
            <figure className="doc-figure">
              <img
                src="./images/waml-hero.png"
                alt="Hand-drawn comparison showing ~120 lines of C Win32 boilerplate versus 3 lines of Waml compiling to a 25 KB app.exe"
                width={1344}
                height={756}
              />
              <figcaption>3 lines of Waml replace ~120 lines of Win32 boilerplate — with High-DPI and Unicode handled automatically.</figcaption>
            </figure>
            <figure className="doc-figure">
              <img
                src="./images/binary-size.png"
                alt="Hand-drawn Hello World binary size chart comparing Electron (~150 MB), Tauri (~8 MB), and Waml (25 KB)"
                width={1344}
                height={756}
              />
              <figcaption>Single standalone executable. Nothing for end users to install.</figcaption>
            </figure>
          </div>
        </section>

        <section id="quick-taste" className="doc-block">
          <h2>Your first app in 20 lines</h2>
          <p>
            Save this as <code>counter.waml</code>, run <code>waml counter.waml</code>, and double-click{' '}
            <code>counter.exe</code>:
          </p>
          <CodeBlock label="counter.waml" code={SNIPPETS.quickTaste} />
        </section>

        <section id="explore-paths" className="doc-block">
          <h2>Explore by task</h2>
          <div className="route-grid">
            <button type="button" className="route-card" onClick={() => onNavigate('get-started')}>
              <span className="route-tag">Start here</span>
              <strong>Download &amp; install Waml</strong>
              <span>Get waml.exe on your PATH, install the VS Code extension, and compile your first app.</span>
            </button>
            <button type="button" className="route-card" onClick={() => onNavigate('tutorials')}>
              <span className="route-tag">Tutorials</span>
              <strong>Build 3 complete apps step by step</strong>
              <span>Reactive settings dialog, SQLite task manager, and a Dark Mode REST API viewer.</span>
            </button>
            <button type="button" className="route-card" onClick={() => onNavigate('examples')}>
              <span className="route-tag">Cookbook</span>
              <strong>Copy-paste full-file examples</strong>
              <span>Notepad, SQLite notes, REST client, 2D Canvas chart, Tray daemon, and UAC admin tool.</span>
            </button>
            <button type="button" className="route-card" onClick={() => onNavigate('ref-api')}>
              <span className="route-tag">Reference</span>
              <strong>UI controls &amp; Standard Library API</strong>
              <span>Look up all 35 controls, db.*, http.*, json.*, fs.*, task.*, and CLI packaging flags.</span>
            </button>
          </div>
        </section>

        <section id="what-you-get" className="doc-block">
          <h2>What comes in the box</h2>
          <div className="specs-grid">
            {SPECS.map((s) => (
              <div key={s.label} className="spec-cell">
                <span className="spec-label">{s.label}</span>
                <strong className="spec-val">{s.value}</strong>
                <span className="spec-note">{s.note}</span>
              </div>
            ))}
          </div>
          <figure className="doc-figure" style={{ marginTop: '1rem' }}>
            <img
              src="./images/one-exe.png"
              alt="Hand-drawn hub diagram showing app.exe (25-47 KB) including SQLite3, HTTP + TLS, JSON, Dark Mode, Daemons + UAC, and Threads"
              width={1344}
              height={756}
            />
            <figcaption>Only the features your code calls are included in your compiled executable.</figcaption>
          </figure>
        </section>
      </>
    );
  }

  if (pageId === 'get-started') {
    return (
      <>
        <section id="install-waml" className="doc-block">
          <h2>1. Download waml.exe and add to PATH</h2>
          <p>
            Waml ships as a single self-contained Windows executable (<code>waml.exe</code>) with zero external compiler
            or linker dependencies. Run the PowerShell commands below to download it and add it to your User{' '}
            <code>PATH</code>:
          </p>
          <CodeBlock label="PowerShell — Install Waml" code={SNIPPETS.installPowershell} />
          <Callout kind="note" title="Building from source instead?">
            If a prebuilt binary is not yet attached on{' '}
            <a href="https://github.com/nadermkhan/waml/releases" target="_blank" rel="noreferrer">
              GitHub Releases ↗
            </a>
            , clone the repo and run <code>.\build.ps1</code> (requires FASM for Windows) to produce{' '}
            <code>waml.exe</code> locally in under a second.
          </Callout>
        </section>

        <section id="install-vscode" className="doc-block">
          <h2>2. Install the VS Code extension</h2>
          <p>
            The official <code>vscode-waml</code> extension adds syntax highlighting, live compile-time diagnostics,
            Quick Fix suggestions, IntelliSense for controls and structs, and <code>F5</code> Build &amp; Run.
          </p>
          <CodeBlock label="PowerShell — Install vscode-waml" code={SNIPPETS.installVscode} />
        </section>

        <section id="first-program" className="doc-block">
          <h2>3. Create and run hello.waml</h2>
          <p>
            Create a file named <code>hello.waml</code> with a <code>&lt;window&gt;</code> layout and a{' '}
            <code>&lt;script&gt;</code> block:
          </p>
          <div className="split-two">
            <div>
              <CodeBlock label="hello.waml" code={SNIPPETS.firstHello} />
              <CodeBlock label="Compile & Run (PowerShell)" code={SNIPPETS.compileHello} />
            </div>
            <figure className="doc-figure">
              <img
                src="./images/controls/window-hello.png"
                alt="Real Windows 11 screenshot of compiled Waml hello.exe showing native greeting label, Say Hello button, and Quit button"
                width={540}
                height={250}
              />
              <figcaption>Your compiled <code>hello.exe</code> is ~25 KB and runs on any 64-bit Windows PC.</figcaption>
            </figure>
          </div>
        </section>

        <section id="package-release" className="doc-block">
          <h2>4. Add an icon, version, and app metadata</h2>
          <p>
            When you are ready to share your app, embed a Windows <code>.ico</code> file, product name, version number,
            and copyright info right from the CLI:
          </p>
          <CodeBlock label="PowerShell — Package a release .exe" code={SNIPPETS.packageRelease} />
        </section>

        <section id="next-steps" className="doc-block">
          <h2>Next steps</h2>
          <div className="route-grid">
            <button type="button" className="route-card" onClick={() => onNavigate('tutorials')}>
              <span className="route-tag">Tutorials</span>
              <strong>Build 3 real apps step by step</strong>
              <span>Modal dialogs, SQLite CRUD, and background HTTPS requests.</span>
            </button>
            <button type="button" className="route-card" onClick={() => onNavigate('examples')}>
              <span className="route-tag">Cookbook</span>
              <strong>Explore extended full-file examples</strong>
              <span>Notepad, Task Manager, REST Client, Canvas Dashboard, Tray Daemon, and UAC Tool.</span>
            </button>
          </div>
        </section>
      </>
    );
  }

  if (pageId === 'tutorials') {
    const sqliteEx = COOKBOOK_EXAMPLES.find((e) => e.id === 'ex-sqlite-notes')!;
    const restEx = COOKBOOK_EXAMPLES.find((e) => e.id === 'ex-rest-client')!;
    return (
      <>
        <section id="tut-reactive" className="doc-block">
          <h2>Tutorial 1: Reactive UI with a modal dialog</h2>
          <p>
            Build a Dark Mode preferences window that opens a custom modal <code>&lt;dialog&gt;</code> and keeps labels
            and progress bars synced automatically using <code>state</code> and <code>{'{{...}}'}</code>.
          </p>
          <ol>
            <li>Declare reactive globals with <code>state userName</code> and <code>state intervalSec</code>.</li>
            <li>Reference them inside markup with <code>{'{{userName}}'}</code> and <code>value={'{{intervalSec}}'}</code>.</li>
            <li>Open the modal with <code>settingsDlg.open()</code> and close it with <code>settingsDlg.close()</code>.</li>
          </ol>
          <CodeBlock label="preferences.waml" code={SNIPPETS.tutReactive} />
          <Callout kind="tip" title="Try it">
            Run <code>waml preferences.waml &amp;&amp; .\preferences.exe</code>. Moving the slider inside the dialog
            updates the main window’s progress bar and label in real time.
          </Callout>
        </section>

        <section id="tut-sqlite" className="doc-block">
          <h2>Tutorial 2: Persistent SQLite task manager</h2>
          <p>
            Save tasks to a local <code>tasks.db</code> SQLite database with schema migrations, prepared statements,
            <code>defer db.finalize(stmt)</code>, and one-click JSON clipboard export.
          </p>
          <div className="split-two">
            <figure className="doc-figure">
              <img
                src="./images/app-todo.svg"
                alt="Waml Task Manager showing task input, priority selector, Add button, task list, Delete Selected, and statusbar"
                width={540}
                height={310}
              />
              <figcaption>All tasks persist across restarts in <code>tasks.db</code> with zero external DB drivers.</figcaption>
            </figure>
            <div>
              <h3>What you learn</h3>
              <ul>
                <li>Initialize tables on startup with <code>onload=&quot;loadTasks()&quot;</code> and close cleanly on <code>onunload=&quot;db.close()&quot;</code>.</li>
                <li>Use <code>db.insert(&quot;tasks&quot;, row)</code> for safe parameterized inserts.</li>
                <li>Read sorted rows with <code>db.prepare</code> + <code>while (db.step(stmt) == 1)</code>.</li>
                <li>Export the entire table to clipboard with <code>clipboard.set(json.stringify(db.findAll(&quot;tasks&quot;)))</code>.</li>
              </ul>
            </div>
          </div>
          <CodeBlock label={sqliteEx.filename} code={sqliteEx.code} />
        </section>

        <section id="tut-api" className="doc-block">
          <h2>Tutorial 3: Dark Mode REST API viewer</h2>
          <p>
            Fetch JSON over HTTPS in a background thread so your window stays responsive, then parse fields safely with{' '}
            <code>json.parse()</code> and <code>json.ok()</code>:
          </p>
          <CodeBlock label={restEx.filename} code={restEx.code} />
          <Callout kind="important" title="Compile & run">
            Run <code>{restEx.compileCmd}</code> and drag the window while a request is in flight — the UI remains
            smooth because <code>task.run</code> runs the network call off the UI thread.
          </Callout>
        </section>
      </>
    );
  }

  if (pageId === 'guide-ui') {
    return (
      <>
        <section id="lifecycle-hooks" className="doc-block">
          <h2>Window events and lifecycle hooks</h2>
          <p>
            Attach event handlers right on <code>&lt;window&gt;</code> for startup, resize, keyboard shortcuts, file
            drag-and-drop, close confirmation, and cleanup:
          </p>
          <CodeBlock label="notes-events.waml" code={SNIPPETS.lifecycle} />
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Attribute</th>
                  <th>When it runs</th>
                  <th>Available <code>event</code> fields</th>
                </tr>
              </thead>
              <tbody>
                <tr><td><code>onload</code></td><td>Once when the window finishes initializing</td><td>—</td></tr>
                <tr><td><code>onclose</code></td><td>When the user clicks X or presses Alt+F4</td><td>Call <code>event.preventDefault()</code> or <code>return false;</code> to cancel closing.</td></tr>
                <tr><td><code>onunload</code></td><td>Right before exit (after active timers stop)</td><td>—</td></tr>
                <tr><td><code>onresize</code></td><td>Whenever a resizable window changes size</td><td><code>event.width</code>, <code>event.height</code></td></tr>
                <tr><td><code>onkeydown</code></td><td>On key press</td><td><code>event.key</code>, <code>event.ctrl</code>, <code>event.shift</code>, <code>event.alt</code></td></tr>
                <tr><td><code>onfocus</code> / <code>onblur</code></td><td>Window gains or loses focus</td><td>—</td></tr>
                <tr><td><code>ondrop</code></td><td>User drops a file from Explorer onto the window</td><td><code>event.file</code> (full file path)</td></tr>
              </tbody>
            </table>
          </div>
        </section>

        <section id="visual-gallery" className="doc-block">
          <h2>Interactive component gallery</h2>
          <p>Switch categories to preview native Windows widgets beside runnable Waml code.</p>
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
                <Callout kind="tip" title="Tips">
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

        <section id="layout-anchoring" className="doc-block">
          <h2>Coordinate-free layout and responsive resizing</h2>
          <p>
            Coordinates (<code>x</code>, <code>y</code>, <code>w</code>, <code>h</code>) are optional. Omit them to
            stack widgets automatically, wrap horizontal groups in <code>&lt;row&gt;</code>, and add{' '}
            <code>resizable=&quot;true&quot;</code> on <code>&lt;window&gt;</code> with{' '}
            <code>anchor=&quot;fill&quot;</code>, <code>anchor=&quot;bottom,right&quot;</code>, or{' '}
            <code>flex=&quot;1&quot;</code> on child controls so they reflow smoothly on resize.
          </p>
          <figure className="doc-figure">
            <img
              src="./images/layout-autolayout.svg"
              alt="Waml coordinate-free auto-layout preview showing stacked label, input, two-column row buttons, progress bar, and docked statusbar"
              width={560}
              height={320}
            />
            <figcaption>Mix coordinate-free containers (&lt;row&gt;, &lt;col&gt;, &lt;div&gt;) with explicit coordinates whenever you want exact pixel placement.</figcaption>
          </figure>
        </section>

        <section id="menus-accel" className="doc-block">
          <h2>Menus, right-click menus, and keyboard shortcuts</h2>
          <p>
            Add top menu bars with <code>&lt;menu title=&quot;&amp;File&quot;&gt;</code> and bind native keyboard
            shortcuts with <code>shortcut=&quot;Ctrl+S&quot;</code> or <code>shortcut=&quot;Ctrl+Shift+O&quot;</code>.
            Add a <code>&lt;contextmenu&gt;</code> block anywhere inside <code>&lt;window&gt;</code> to provide a native
            right-click popup menu.
          </p>
        </section>

        <section id="modal-dialogs" className="doc-block">
          <h2>Custom modal &lt;dialog&gt; windows</h2>
          <p>
            Declare reusable modal popups alongside <code>&lt;window&gt;</code> using{' '}
            <code>&lt;dialog id=&quot;myDlg&quot; title=&quot;...&quot;&gt;</code>. Open them with{' '}
            <code>myDlg.open()</code> and dismiss them with <code>myDlg.close()</code>. Full example in{' '}
            <a
              href="#/tutorials?h=tut-reactive"
              onClick={(e) => {
                e.preventDefault();
                onNavigate('tutorials', 'tut-reactive');
              }}
            >
              Tutorial 1
            </a>
            .
          </p>
        </section>

        <section id="reactive-state" className="doc-block">
          <h2>Reactive state and {'{{...}}'} bindings</h2>
          <p>
            Declare globals with <code>state</code> (for example <code>state count: int = 0;</code>) and embed{' '}
            <code>{'{{count}}'}</code> in labels or <code>value={'{{count}}'}</code> on progress bars. Whenever your
            script updates <code>count</code>, every bound widget refreshes automatically.
          </p>
        </section>

        <section id="dark-canvas-embed" className="doc-block">
          <h2>Windows 11 Dark Mode, &lt;canvas&gt;, &lt;img&gt;, and embed:</h2>
          <ul>
            <li><strong>Dark Mode:</strong> add <code>theme=&quot;dark&quot;</code> on <code>&lt;window&gt;</code> for dark title bars, dark control themes, and dark input surfaces.</li>
            <li><strong>2D Canvas:</strong> draw charts, previews, or custom graphics with <code>.clear</code>, <code>.fillRect</code>, <code>.drawRect</code>, <code>.drawLine</code>, <code>.fillCircle</code>, <code>.drawText</code>, and <code>.drawImage</code>.</li>
            <li><strong>Single-EXE images:</strong> write <code>&lt;img src=&quot;embed:logo.png&quot; /&gt;</code> or <code>cv.drawImage(0, 0, 48, 48, &quot;embed:logo.png&quot;)</code> to pack PNG/JPG/BMP files right inside your <code>.exe</code> (up to 16 files / 2 MB total).</li>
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
            Use <code>let</code> (or <code>var</code>) for mutable variables, <code>const</code> for values that cannot
            be reassigned (caught at compile time with <code>E0302</code>), and <code>state</code> for reactive globals
            bound to UI markup via <code>{'{{...}}'}</code>.
          </p>
        </section>

        <section id="types-null" className="doc-block">
          <h2>Static types and null safety (T? and ??)</h2>
          <p>
            Available types: <code>int</code>, <code>float</code>, <code>string</code>, <code>bool</code>,{' '}
            <code>array</code>, typed arrays (<code>string[]</code>, <code>int[]</code>, <code>Order[]</code>),{' '}
            <code>map</code>, <code>ptr</code>, and <code>struct</code>. Every type is non-nullable unless annotated
            with <code>?</code>:
          </p>
          <ul>
            <li>Assigning <code>null</code> to a non-nullable variable fails at compile time (<code>E0315</code>).</li>
            <li>Using a nullable <code>T?</code> without unwrapping via <code>??</code> fails at compile time (<code>E0316</code>).</li>
          </ul>
          <CodeBlock label="orders-language-tour.waml" code={SNIPPETS.langFull} />
        </section>

        <section id="floats-math" className="doc-block">
          <h2>Floating-point numbers and Math.*</h2>
          <p>
            Use <code>float</code> (aliases <code>f64</code>, <code>double</code>) for decimal math. Integers widen to{' '}
            <code>float</code> automatically in mixed arithmetic. Convert with <code>Float(&quot;3.14&quot;)</code> /{' '}
            <code>Number(x)</code> and use <code>Math.sqrt</code>, <code>Math.abs</code>, <code>Math.floor</code>,{' '}
            <code>Math.ceil</code>, <code>Math.round</code>, <code>Math.sin</code>, <code>Math.cos</code>, and{' '}
            <code>Math.random(max)</code>.
          </p>
        </section>

        <section id="structs-arrays" className="doc-block">
          <h2>Structs and typed arrays (Task[])</h2>
          <p>
            Define typed data records with <code>struct Name {'{ field: Type; }'}</code> and construct them with{' '}
            <code>new Name(...)</code>. Typed arrays like <code>Order[]</code> preserve the struct schema when indexing (
            <code>orders[0].item</code>) or iterating with <code>for (let o of orders)</code>, catching typos at compile
            time.
          </p>
        </section>

        <section id="control-flow" className="doc-block">
          <h2>Conditionals, loops, for..of, break, and continue</h2>
          <p>
            Write standard <code>if / else if / else</code>, <code>while</code>, <code>for (let i = 0; i &lt; n; i++)</code>,
            and <code>for (let item of list)</code> loops with full <code>break</code> and <code>continue</code> support
            across nested loops.
          </p>
        </section>

        <section id="defer" className="doc-block">
          <h2>Automatic cleanup with defer</h2>
          <p>
            Place <code>defer stmt;</code> or <code>defer {'{ ... }'}</code> right after opening a database, prepared
            statement, or memory buffer. Deferred cleanups always run in last-in, first-out order before every early{' '}
            <code>return</code> or normal function exit, without altering the returned value.
          </p>
        </section>

        <section id="modules-collections" className="doc-block">
          <h2>Importing modules, arrays, and maps</h2>
          <p>
            Split shared helpers into reusable files with <code>import &quot;math_mod.waml&quot; as math;</code> and call{' '}
            <code>math.square(9)</code>. Arrays support <code>.push</code>, <code>.pop</code>, <code>.clear</code>, and{' '}
            <code>.length</code>; maps support <code>.set(k, v)</code>, <code>.get(k)</code>, <code>.has(k)</code>,{' '}
            <code>.delete(k)</code>, <code>.clear()</code>, and <code>.size</code> with dynamic auto-growth.
          </p>
        </section>
      </>
    );
  }

  if (pageId === 'guide-concurrency') {
    return (
      <>
        <section id="ui-workers" className="doc-block">
          <h2>Keep the UI responsive with task.run</h2>
          <p>
            Never block button clicks with slow HTTPS calls or file scans. Pass a worker function and a completion
            callback to <code>task.run(workFn, doneFn)</code> — Waml runs <code>workFn</code> on a background thread and
            automatically calls <code>doneFn(result)</code> back on the UI thread so updating widgets is always safe:
          </p>
          <CodeBlock label="background-fetch.waml" code={SNIPPETS.concurrencyRun} />
          <figure className="doc-figure">
            <img
              src="./images/runtime-memory-model.png"
              alt="Hand-drawn diagram showing UI Thread sending work via task.run to Worker Thread and receiving results safely via WM_APP+1"
              width={1344}
              height={756}
            />
            <figcaption>Keep slow work on worker threads and update UI controls only in your completion callback.</figcaption>
          </figure>
        </section>

        <section id="parallel-jobs" className="doc-block">
          <h2>Run parallel jobs with task.spawn and join</h2>
          <p>
            In CLI tools or batch processors, launch multiple background tasks concurrently with{' '}
            <code>task.spawn(fn)</code> and collect their results with <code>task.join(handle)</code> (integers) or{' '}
            <code>task.joinStr(handle)</code> (strings):
          </p>
          <CodeBlock label="parallel-jobs.waml" code={SNIPPETS.concurrencySpawn} />
        </section>

        <section id="memory-tips" className="doc-block">
          <h2>Managing memory in long-running apps and daemons</h2>
          <ul>
            <li>Local string variables clean up automatically when a function returns, and reassigned strings release their old memory automatically.</li>
            <li>Background <code>&lt;daemon&gt;</code> loops reclaim temporary string memory automatically between every tick.</li>
            <li>In tight custom <code>while</code> loops that build thousands of temporary strings, call <code>arena.reset()</code> periodically to keep memory flat.</li>
            <li>For large temporary arrays or maps inside long-running loops, call <code>mem.freeArr(a)</code> or <code>mem.freeMap(m)</code> when finished.</li>
          </ul>
        </section>

        <section id="crash-traces" className="doc-block">
          <h2>Automatic .waml:line crash traces</h2>
          <p>
            If your program ever hits an unexpected low-level fault (such as dereferencing a null raw <code>ptr</code>),
            Waml automatically reports the exact source file and line number — for example{' '}
            <code>waml crash: exception 0xC0000005 at app.waml:42</code> — in the terminal (CLI) or an error popup (GUI)
            without needing external debug symbol files.
          </p>
        </section>
      </>
    );
  }

  if (pageId === 'guide-system') {
    return (
      <>
        <section id="one-exe" className="doc-block">
          <h2>One executable, zero external DLLs</h2>
          <p>
            Everything below is built into Waml’s standard library and included in your executable only when your code
            actually calls it.
          </p>
          <figure className="doc-figure">
            <img
              src="./images/one-exe.png"
              alt="Hand-drawn hub diagram showing app.exe (25-47 KB) connected to SQLite3, HTTP + TLS, JSON, Dark Mode, Daemons + UAC, and Threads"
              width={1344}
              height={756}
            />
            <figcaption>No npm install, no DLL deployment folders — just copy your single .exe.</figcaption>
          </figure>
        </section>

        <section id="sqlite" className="doc-block">
          <h2>Local SQLite databases (db.*)</h2>
          <p>
            Store structured app data in a local SQLite3 file (or <code>&quot;:memory:&quot;</code>) with automatic WAL
            mode, transactions, schema versioning, and parameterized queries:
          </p>
          <CodeBlock label="sqlite-example.waml" code={SNIPPETS.sqliteGuide} />
        </section>

        <section id="http-json" className="doc-block">
          <h2>HTTPS requests and JSON (http.*, json.*)</h2>
          <p>
            Call REST APIs over HTTPS with automatic Windows TLS validation and parse or serialize JSON cleanly:
          </p>
          <CodeBlock label="http-json-example.waml" code={SNIPPETS.httpJsonGuide} />
        </section>

        <section id="os-essentials" className="doc-block">
          <h2>Files, environment, clipboard, and processes</h2>
          <p>Build standalone Windows automation and CLI utilities using <code>env</code>, <code>fs</code>, <code>clipboard</code>, and <code>process</code>:</p>
          <CodeBlock label="cli-automation.waml" code={SNIPPETS.osGuide} />
        </section>

        <section id="dialogs-ffi" className="doc-block">
          <h2>Native Windows dialogs and calling C DLLs</h2>
          <div className="split-two">
            <figure className="doc-figure">
              <img
                src="./images/controls/controls-dialog.png"
                alt="Real Windows 11 screenshot of a native modal Waml dialog window open over a disabled owner window"
                width={520}
                height={320}
              />
              <figcaption>Real modal <code>&lt;dialog&gt;</code> plus 16 built-in native dialogs and typed <code>extern</code> calls into any Windows or custom C DLL.</figcaption>
            </figure>
            <CodeBlock label="dialogs-and-dll.waml" code={SNIPPETS.ffiGuide} />
          </div>
        </section>

        <section id="daemons-uac" className="doc-block">
          <h2>System-tray daemons, Windows services, and UAC</h2>
          <p>
            Build silent background monitors with <code>&lt;daemon&gt;</code> (tray icon, toast notifications, single
            instance lock, append-only logs) or Windows services with <code>&lt;service&gt;</code>. Apps launch with
            standard user privileges by default — add <code>shield</code> on a <code>&lt;button&gt;</code> and call{' '}
            <code>uac.elevate()</code> only when admin rights are needed.
          </p>
          <figure className="doc-figure">
            <img
              src="./images/uac-shield-daemon.svg"
              alt="Waml UAC and Service Manager showing standard user status, native UAC shield buttons, and tray notification"
              width={560}
              height={270}
            />
            <figcaption>
              See complete runnable apps in the{' '}
              <a
                href="#/examples?h=ex-tray-daemon"
                onClick={(e) => {
                  e.preventDefault();
                  onNavigate('examples', 'ex-tray-daemon');
                }}
              >
                Examples Cookbook
              </a>
              .
            </figcaption>
          </figure>
        </section>
      </>
    );
  }

  // examples cookbook
  const cats: CookbookExample['category'][] = ['Desktop UI', 'Database', 'Networking', 'Graphics', 'Background & Admin'];
  return (
    <section id="cookbook-browser" className="doc-block">
      <h2>Browse full-file examples</h2>
      <p>
        Every recipe below is a complete, standalone <code>.waml</code> file ready to save, compile with{' '}
        <code>waml</code>, and customize for your own projects.
      </p>
      <div className="chip-row" role="group" aria-label="Filter cookbook examples">
        <button
          type="button"
          className={`filter-btn ${cookbookCat === 'all' ? 'active' : ''}`}
          onClick={() => setCookbookCat('all')}
        >
          All ({COOKBOOK_EXAMPLES.length})
        </button>
        {cats.map((c) => (
          <button
            key={c}
            type="button"
            className={`filter-btn ${cookbookCat === c ? 'active' : ''}`}
            onClick={() => setCookbookCat(c)}
          >
            {c}
          </button>
        ))}
      </div>

      <div className="api-stack">
        {filteredCookbook.map((ex) => (
          <section key={ex.id} id={ex.id} className="api-ns-card">
            <div className="api-ns-head">
              <div>
                <span className="route-tag">{ex.category}</span>
                <h3>{ex.title}</h3>
              </div>
              <code className="pill-code">{ex.filename}</code>
            </div>
            <p className="api-ns-summary">{ex.summary}</p>
            <div className="chip-row">
              {ex.highlights.map((h) => (
                <span key={h} className="meta-pill">
                  {h}
                </span>
              ))}
            </div>
            <CodeBlock label={`Compile command`} code={ex.compileCmd} />
            <CodeBlock label={ex.filename} code={ex.code} />
          </section>
        ))}
      </div>
    </section>
  );
}
