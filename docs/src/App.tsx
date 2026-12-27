import { useEffect, useMemo, useRef, useState } from 'react';
import { CodeBlock } from './components/CodeBlock';
import {
  CLI_FLAGS,
  CODE_AUTOLAYOUT,
  CODE_BUILD,
  CODE_DAEMON,
  CODE_DIAG,
  CODE_FFI,
  CODE_HELLO,
  CODE_SIGN,
  CODE_TODO,
  CODE_TYPES,
  CONTROLS,
  DIAGNOSTICS,
  FAQ_ITEMS,
  GALLERY_TABS,
  NAV_ITEMS,
  RESEARCH_REFS,
  SPECS,
  type GalleryTab,
} from './data';

type DiagFilter = 'all' | 'error' | 'warning' | 'Type & Null' | 'HTML' | 'JS / DOM';
type ControlFilter = 'all' | 'root' | 'standard' | 'comctl6';

export default function App() {
  const [activeId, setActiveId] = useState('overview');
  const [menuOpen, setMenuOpen] = useState(false);
  const [query, setQuery] = useState('');
  const [galleryTab, setGalleryTab] = useState<GalleryTab['id']>('inputs');
  const [diagFilter, setDiagFilter] = useState<DiagFilter>('all');
  const [ctrlFilter, setCtrlFilter] = useState<ControlFilter>('all');
  const searchRef = useRef<HTMLInputElement>(null);

  useEffect(() => {
    const onKey = (e: KeyboardEvent) => {
      if ((e.key === '/' && document.activeElement !== searchRef.current) || (e.ctrlKey && e.key.toLowerCase() === 'k')) {
        e.preventDefault();
        searchRef.current?.focus();
      } else if (e.key === 'Escape') {
        setMenuOpen(false);
        setQuery('');
        searchRef.current?.blur();
      }
    };
    window.addEventListener('keydown', onKey);
    return () => window.removeEventListener('keydown', onKey);
  }, []);

  useEffect(() => {
    const sections = NAV_ITEMS.map((n) => document.getElementById(n.id)).filter(Boolean) as HTMLElement[];
    const obs = new IntersectionObserver(
      (entries) => {
        const visible = entries.find((entry) => entry.isIntersecting);
        if (visible) {
          setActiveId(visible.target.id);
        }
      },
      { rootMargin: '-18% 0px -68% 0px' },
    );
    sections.forEach((s) => obs.observe(s));
    return () => obs.disconnect();
  }, []);

  const searchResults = useMemo(() => {
    const q = query.trim().toLowerCase();
    if (!q) return [];
    const hits: { tag: string; label: string; href: string }[] = [];
    for (const c of CONTROLS) {
      if (`${c.tag} ${c.aliases} ${c.win32} ${c.attrs} ${c.scriptApi}`.toLowerCase().includes(q)) {
        hits.push({ tag: 'Control', label: `${c.tag} — ${c.win32} (${c.scriptApi})`, href: '#controls' });
      }
    }
    for (const f of CLI_FLAGS) {
      if (`${f.flag} ${f.desc}`.toLowerCase().includes(q)) {
        hits.push({ tag: 'CLI', label: `${f.flag} — ${f.desc}`, href: '#cli' });
      }
    }
    for (const d of DIAGNOSTICS) {
      if (`${d.code} ${d.category} ${d.summary}`.toLowerCase().includes(q)) {
        hits.push({ tag: d.code, label: d.summary, href: '#diagnostics' });
      }
    }
    for (const item of FAQ_ITEMS) {
      if (`${item.q} ${item.a}`.toLowerCase().includes(q)) {
        hits.push({ tag: 'FAQ', label: item.q, href: '#faq' });
      }
    }
    return hits.slice(0, 14);
  }, [query]);

  const currentGallery = useMemo(
    () => GALLERY_TABS.find((t) => t.id === galleryTab) ?? GALLERY_TABS[0],
    [galleryTab],
  );

  const filteredControls = useMemo(() => {
    if (ctrlFilter === 'all') return CONTROLS;
    return CONTROLS.filter((c) => c.group === ctrlFilter);
  }, [ctrlFilter]);

  const filteredDiags = useMemo(() => {
    if (diagFilter === 'all') return DIAGNOSTICS;
    if (diagFilter === 'error' || diagFilter === 'warning') {
      return DIAGNOSTICS.filter((d) => d.kind === diagFilter);
    }
    return DIAGNOSTICS.filter((d) => d.category === diagFilter);
  }, [diagFilter]);

  const navGroups = useMemo(() => {
    const map = new Map<string, typeof NAV_ITEMS>();
    for (const item of NAV_ITEMS) {
      const list = map.get(item.group) ?? [];
      list.push(item);
      map.set(item.group, list);
    }
    return Array.from(map.entries());
  }, []);

  return (
    <>
      <a className="skip-link" href="#main-content">
        Skip to content
      </a>

      <header className="topbar">
        <div className="topbar-left">
          <button
            type="button"
            className="menu-btn"
            aria-label="Toggle navigation menu"
            aria-expanded={menuOpen}
            onClick={() => setMenuOpen((o) => !o)}
          >
            Menu
          </button>
          <a href="#overview" className="brand">
            <span className="brand-mark" aria-hidden="true">
              W
            </span>
            <span>Waml</span>
            <span className="brand-ver">v3.0 Docs</span>
          </a>
        </div>
        <div className="topbar-right">
          <div className="search-box">
            <input
              ref={searchRef}
              type="search"
              className="search-input"
              placeholder="Search controls, flags, E0301..."
              aria-label="Search documentation"
              value={query}
              onChange={(e) => setQuery(e.target.value)}
            />
            <span className="search-kbd" aria-hidden="true">
              /
            </span>
          </div>
          <a className="top-link" href="https://github.com/nadermkhan/waml" target="_blank" rel="noreferrer">
            GitHub
          </a>
          <a className="top-link" href="./llms.txt">
            llms.txt
          </a>
        </div>
      </header>

      <div className="shell">
        <nav className={`sidebar ${menuOpen ? 'open' : ''}`} aria-label="Documentation sections">
          {navGroups.map(([group, items]) => (
            <div key={group} className="nav-group">
              <p className="nav-group-label">{group}</p>
              <ul className="nav-list">
                {items.map((item) => (
                  <li key={item.id}>
                    <a
                      href={`#${item.id}`}
                      className={`nav-link ${activeId === item.id ? 'active' : ''}`}
                      onClick={() => setMenuOpen(false)}
                    >
                      {item.label}
                    </a>
                  </li>
                ))}
              </ul>
            </div>
          ))}
        </nav>

        <main id="main-content" className="content">
          {query.trim() && (
            <aside className="search-results" aria-live="polite">
              <div className="search-results-head">
                <span>
                  {searchResults.length} result{searchResults.length === 1 ? '' : 's'} for &ldquo;{query.trim()}&rdquo;
                </span>
                <button type="button" className="clear-btn" onClick={() => setQuery('')}>
                  Clear (Esc)
                </button>
              </div>
              {searchResults.length === 0 ? (
                <p className="empty-state">
                  No controls, CLI flags, diagnostics, or FAQ entries matched. Try searching for <code>button</code>,{' '}
                  <code>E0315</code>, <code>--uac</code>, or <code>listbox</code>.
                </p>
              ) : (
                <ul className="result-list">
                  {searchResults.map((hit, idx) => (
                    <li key={`${hit.tag}-${idx}`} className="result-item">
                      <span className="result-tag">{hit.tag}</span>
                      <a href={hit.href} onClick={() => setQuery('')}>
                        {hit.label}
                      </a>
                    </li>
                  ))}
                </ul>
              )}
            </aside>
          )}

          {/* Section 0: Honest Positioning Masthead */}
          <section id="overview" className="masthead">
            <div>
              <p className="eyebrow">Waml v3.0 · Native Win32 Language &amp; Learning Guide</p>
              <h1>A declarative Win32 language with familiar markup and scripting.</h1>
              <p className="lead">
                Waml is a compiled programming language built specifically for native Windows desktop apps, daemons,
                and SCM services. It borrows readable HTML-style tags for Win32 controls and JavaScript/TypeScript-style
                logic in <code>&lt;script&gt;</code> — compiling <code>.waml</code> source straight into standalone
                28–39 KB PE64 executables via a 125 KB FASM x86-64 compiler by <strong>Nader Mahbub Khan</strong>.
              </p>
              <div className="cta-row">
                <a className="btn-primary" href="#lesson-1">
                  Start Lesson 1
                </a>
                <a className="btn-secondary" href="#gallery">
                  Explore Visual Controls
                </a>
                <a className="btn-secondary" href="https://github.com/nadermkhan/waml" target="_blank" rel="noreferrer">
                  GitHub Repo
                </a>
              </div>
            </div>

            <figure className="preview-figure">
              <img
                src="./images/window-hello.svg"
                alt="Hello Waml native Windows 11 Win32 window with label, Say Hello button, Quit button, and MessageBoxW popup"
                width={540}
                height={250}
              />
              <figcaption>
                What 13 lines of <code>examples/hello.waml</code> render on Windows: real Win32 controls, zero browser.
              </figcaption>
            </figure>
          </section>

          {/* Honest Is / Is Not clarity box */}
          <div className="clarity-grid" aria-label="What Waml is and is not">
            <div className="panel panel-is">
              <h3>What Waml Is</h3>
              <ul>
                <li>A standalone Win32 language with 24 native Common Controls v6 tags.</li>
                <li>Compiled directly to hardened x86-64 PE64 binaries (28–39 KB) with UTF-16LE Unicode &amp; DPI v2.</li>
                <li>Equipped with static types, null safety (<code>T?</code>, <code>??</code>), C FFI, daemons, and UAC APIs.</li>
              </ul>
            </div>
            <div className="panel panel-not">
              <h3>What Waml Is Not</h3>
              <ul>
                <li>Not a web browser, WebView2 wrapper, or Electron packager.</li>
                <li>Not a compiler for arbitrary browser HTML5/CSS, DOM APIs, React, or Node.js packages.</li>
                <li>No CSS flexbox or web stylesheets — layout uses native Win32 coordinates or Waml auto-layout tags.</li>
              </ul>
            </div>
          </div>

          <div className="specs-grid" aria-label="Verified compiler specifications">
            {SPECS.map((s) => (
              <div key={s.label} className="spec-cell">
                <div className="spec-label">{s.label}</div>
                <div className="spec-val">{s.value}</div>
                <div className="spec-note">{s.note}</div>
              </div>
            ))}
          </div>

          {/* Lesson 1: First Window */}
          <article id="lesson-1" className="doc-section">
            <p className="step-kicker">Lesson 1 · 2 minutes</p>
            <h2>Your First Native Windows App</h2>
            <p className="section-intro">
              Every Waml GUI file has two parts: a <code>&lt;window&gt;</code> block declaring native Win32 controls,
              and a <code>&lt;script&gt;</code> block handling clicks and state. Give any control an{' '}
              <code>id=&quot;...&quot;</code> and update it directly by name.
            </p>
            <div className="learn-split">
              <div>
                <CodeBlock label="examples/hello.waml" code={CODE_HELLO} />
                <CodeBlock label="Build & Run (PowerShell)" code={CODE_BUILD} />
              </div>
              <div className="learn-notes">
                <h3>How this works</h3>
                <ol className="step-list">
                  <li>
                    <strong>Fixed window by default:</strong> <code>&lt;window&gt;</code> creates a non-resizable
                    Win32 window unless you add <code>resizable=&quot;true&quot;</code>.
                  </li>
                  <li>
                    <strong>Event attributes:</strong> <code>onclick=&quot;sayHi()&quot;</code> compiles directly to a
                    native <code>WM_COMMAND</code> handler.
                  </li>
                  <li>
                    <strong>Direct control access:</strong> <code>info.text = &quot;...&quot;</code> calls{' '}
                    <code>SetWindowTextW</code> in UTF-16LE.
                  </li>
                  <li>
                    <strong>Built-in dialogs:</strong> <code>alert(...)</code> opens a native Win32{' '}
                    <code>MessageBoxW</code> dialog — no runtime DLLs required.
                  </li>
                </ol>
              </div>
            </div>
          </article>

          {/* Lesson 2: Auto-Layout */}
          <article id="lesson-2" className="doc-section">
            <p className="step-kicker">Lesson 2 · Layout without math</p>
            <h2>Coordinate-Free Auto-Layout</h2>
            <p className="section-intro">
              You never have to calculate pixel positions unless you want to. Omit <code>x</code>, <code>y</code>,{' '}
              <code>w</code>, and <code>h</code> — Waml stacks controls vertically, places side-by-side controls inside{' '}
              <code>&lt;row&gt;</code>, and docks <code>&lt;statusbar&gt;</code> to the bottom automatically.
            </p>
            <div className="learn-split">
              <CodeBlock label="examples/autolayout.waml" code={CODE_AUTOLAYOUT} />
              <figure className="preview-figure">
                <img
                  src="./images/layout-autolayout.svg"
                  alt="Waml coordinate-free auto-layout preview showing stacked label, input, two-column row buttons, progress bar, and docked statusbar"
                  width={560}
                  height={320}
                />
                <figcaption>
                  Layout containers: <code>&lt;div&gt;</code>, <code>&lt;section&gt;</code>, <code>&lt;form&gt;</code>,{' '}
                  <code>&lt;row&gt;</code> / <code>&lt;hstack&gt;</code>, <code>&lt;col&gt;</code> /{' '}
                  <code>&lt;vstack&gt;</code>, and <code>&lt;br /&gt;</code>. Mix with explicit 96-DPI{' '}
                  <code>x y w h</code> whenever needed.
                </figcaption>
              </figure>
            </div>
          </article>

          {/* Lesson 3: Build a To-Do App */}
          <article id="lesson-3" className="doc-section">
            <p className="step-kicker">Lesson 3 · Interactive state, lists &amp; timers</p>
            <h2>Build a Complete To-Do Manager</h2>
            <p className="section-intro">
              Combine <code>&lt;input&gt;</code>, <code>&lt;checkbox&gt;</code>, <code>&lt;listbox&gt;</code>,{' '}
              <code>confirm()</code>, and a 1-second <code>&lt;timer&gt;</code> into a 29 KB native desktop app.
            </p>
            <div className="learn-split">
              <figure className="preview-figure">
                <img
                  src="./images/app-todo.svg"
                  alt="Waml Tasks app showing task input, Add button, urgent checkbox, listbox with items, Remove Selected, Clear All, and live timer"
                  width={540}
                  height={310}
                />
                <figcaption>
                  <code>examples/todo.waml</code> — compiles to <code>build\todo.exe</code> (29,696 bytes).
                </figcaption>
              </figure>
              <CodeBlock label="examples/todo.waml" code={CODE_TODO} />
            </div>
          </article>

          {/* Visual Component Gallery */}
          <article id="gallery" className="doc-section">
            <p className="step-kicker">Component Visual Guide</p>
            <h2>Visual Gallery: See Every Win32 Widget With Its Code</h2>
            <p className="section-intro">
              Switch tabs to inspect how Waml&rsquo;s 24 native Win32 &amp; Common Controls v6 widgets look on Windows
              next to the exact <code>.waml</code> markup and <code>&lt;script&gt;</code> API that drives them.
            </p>

            <div className="filter-row" role="tablist" aria-label="Component gallery categories">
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

            <div className="gallery-card" role="tabpanel">
              <div className="gallery-head">
                <h3>{currentGallery.title}</h3>
                <p>{currentGallery.summary}</p>
              </div>
              <div className="learn-split">
                <div>
                  <figure className="preview-figure">
                    <img
                      src={currentGallery.image}
                      alt={currentGallery.imageAlt}
                      width={560}
                      height={300}
                    />
                    <figcaption>{currentGallery.caption}</figcaption>
                  </figure>
                  <div className="tips-box">
                    <p className="tips-title">Learner Notes</p>
                    <ul>
                      {currentGallery.tips.map((tip) => (
                        <li key={tip}>{tip}</li>
                      ))}
                    </ul>
                  </div>
                </div>
                <CodeBlock label={currentGallery.codeLabel} code={currentGallery.code} />
              </div>
            </div>
          </article>

          {/* All 24 Controls Reference Table */}
          <article id="controls" className="doc-section">
            <h2>All 24 Controls &amp; Root Tags Reference</h2>
            <p className="section-intro">
              Filter by category to look up tag aliases, underlying Win32 class names, and how to access each control
              from <code>&lt;script&gt;</code>.
            </p>
            <div className="filter-row" role="group" aria-label="Filter controls">
              {(
                [
                  ['all', 'All (27)'],
                  ['root', 'Roots (3)'],
                  ['standard', 'Standard Win32 (12)'],
                  ['comctl6', 'Common Controls v6 (12)'],
                ] as [ControlFilter, string][]
              ).map(([val, label]) => (
                <button
                  key={val}
                  type="button"
                  className={`filter-btn ${ctrlFilter === val ? 'active' : ''}`}
                  onClick={() => setCtrlFilter(val)}
                >
                  {label}
                </button>
              ))}
            </div>
            <div className="table-wrap">
              <table>
                <thead>
                  <tr>
                    <th>Tag</th>
                    <th>Aliases</th>
                    <th>Win32 Class</th>
                    <th>Script Access</th>
                    <th>Attributes</th>
                  </tr>
                </thead>
                <tbody>
                  {filteredControls.map((c) => (
                    <tr key={c.tag}>
                      <td>
                        <code>{c.tag}</code>
                      </td>
                      <td>{c.aliases}</td>
                      <td>
                        <code>{c.win32}</code>
                      </td>
                      <td>
                        <code>{c.scriptApi}</code>
                      </td>
                      <td>{c.attrs}</td>
                    </tr>
                  ))}
                </tbody>
              </table>
            </div>
          </article>

          {/* Scripting, Static Types, Null Safety & Modules */}
          <article id="script" className="doc-section">
            <h2>Static Types, Null Safety, Modules &amp; Memory</h2>
            <p className="section-intro">
              Start untyped while prototyping, or add TypeScript-style annotations (<code>int</code>,{' '}
              <code>string</code>, <code>bool</code>, <code>array</code>, <code>map</code>, <code>ptr</code>) and
              nullable types (<code>T?</code>) so Waml catches bugs before an executable is ever written.
            </p>
            <CodeBlock label="types, null safety, modules & mem.*" code={CODE_TYPES} />
            <div className="two-col">
              <div className="panel">
                <h3>How Null Safety Protects You</h3>
                <ul>
                  <li>
                    <code>E0315</code> stops you from storing <code>null</code> in a non-nullable variable or parameter.
                  </li>
                  <li>
                    <code>E0316</code> stops you from dereferencing a <code>T?</code> value before unwrapping it with{' '}
                    <code>??</code> or checking <code>!= null</code>.
                  </li>
                  <li>
                    Namespaced imports (<code>import &quot;mod.waml&quot; as ns;</code>) verify argument counts and
                    types at compile time.
                  </li>
                </ul>
              </div>
              <div className="panel">
                <h3>Common Control &amp; Utility Methods</h3>
                <ul>
                  <li>
                    Controls: <code>.show()</code>, <code>.hide()</code>, <code>.enable()</code>,{' '}
                    <code>.disable()</code>, <code>.focus()</code>, <code>.tip(&quot;Hint&quot;)</code>
                  </li>
                  <li>
                    Files &amp; OS: <code>readFile(path)</code>, <code>writeFile(path, text)</code>,{' '}
                    <code>openUrl(url)</code>, <code>beep()</code>, <code>exit([code])</code>
                  </li>
                  <li>
                    Console &amp; Math: <code>console.log(x)</code>, <code>Number(s)</code>, <code>String(n)</code>,{' '}
                    <code>Math.random(max)</code>, <code>Date.now()</code>
                  </li>
                </ul>
              </div>
            </div>
          </article>

          {/* Room SQLite3 Database */}
          <article id="database" className="doc-section">
            <p className="step-kicker">Persistence · Windows built-in winsqlite3.dll</p>
            <h2>Room-Style Embedded SQLite3 Database (<code>db.*</code>)</h2>
            <p className="section-intro">
              Store structured app data with real ACID SQLite3 (WAL mode, foreign keys, transactions, schema migration
              versioning, and SQL-injection-safe parameterized queries) — zero extra DLLs bundled.
            </p>
            <div className="two-col">
              <div className="panel">
                <h3>Room-Style CRUD &amp; Migrations</h3>
                <ul>
                  <li>
                    <code>db.open(path)</code> / <code>db.close()</code> (supports <code>&quot;:memory:&quot;</code>)
                  </li>
                  <li>
                    <code>db.table(name, schema)</code> creates tables with <code>IF NOT EXISTS</code>
                  </li>
                  <li>
                    <code>db.insert(table, rowMap)</code> binds values safely via <code>sqlite3_bind_text</code>
                  </li>
                  <li>
                    <code>db.findAll(table)</code>, <code>db.findById(table, id)</code>,{' '}
                    <code>db.deleteById(table, id)</code>, <code>db.count(table)</code>
                  </li>
                  <li>
                    <code>db.getText(row, col)</code> &amp; <code>db.getInt(row, col)</code> for typed row reads
                  </li>
                  <li>
                    <code>db.version()</code> / <code>db.setVersion(v)</code> via <code>PRAGMA user_version</code>
                  </li>
                </ul>
              </div>
              <div className="panel">
                <h3>Transactions &amp; Prepared Statements</h3>
                <ul>
                  <li>
                    <code>db.begin()</code>, <code>db.commit()</code>, <code>db.rollback()</code>
                  </li>
                  <li>
                    <code>db.prepare(sql)</code>, <code>db.bindInt</code>, <code>db.bindText</code>,{' '}
                    <code>db.bindNull</code>
                  </li>
                  <li>
                    <code>db.step(stmt)</code> (<code>1</code>=row, <code>0</code>=done, <code>-1</code>=error)
                  </li>
                  <li>
                    <code>db.colInt</code>, <code>db.colText</code>, <code>db.colCount</code>, <code>db.finalize</code>
                  </li>
                  <li>
                    <code>db.query(sql)</code>, <code>db.queryInt(sql)</code>, <code>db.queryText(sql)</code>,{' '}
                    <code>db.error()</code>
                  </li>
                </ul>
              </div>
            </div>
            <CodeBlock
              label="examples/room_tasks.waml (excerpt)"
              code={`db.open("waml_tasks.db");
db.table("tasks", "id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL");
if (db.version() == 0) { db.setVersion(1); }

let row: map = {};
row.set("title", "Ship Room DB in Waml");
let newId: int = db.insert("tasks", row);

let fetched: map = db.findById("tasks", newId);
console.log(db.getText(fetched, "title"));   // Ship Room DB in Waml
console.log("Total: " + db.count("tasks"));  // Total: 1`}
            />
          </article>

          {/* Dialogs & C FFI */}
          <article id="ffi-dialogs" className="doc-section">
            <h2>Native Dialog Suite &amp; C FFI</h2>
            <p className="section-intro">
              Invoke 16 built-in Win32 dialogs in one line, or call any exported function in Windows or custom C DLLs
              using compile-time checked <code>extern</code> trampolines (up to 8 arguments) and dynamic{' '}
              <code>ffi.*</code>.
            </p>
            <div className="learn-split">
              <figure className="preview-figure">
                <img
                  src="./images/dialogs-suite.svg"
                  alt="Preview of Waml native Win32 dialogs including modal prompt, confirmCancel, openFile, saveFile, pickFolder, pickColor, and pickFont"
                  width={560}
                  height={220}
                />
                <figcaption>
                  All 16 dialogs: <code>alert</code>, <code>info</code>, <code>warn</code>, <code>error</code>,{' '}
                  <code>confirm</code>, <code>confirmCancel</code>, <code>retryCancel</code>, <code>msgBox</code>,{' '}
                  <code>prompt</code>, <code>openFile</code>, <code>saveFile</code>, <code>pickFolder</code>,{' '}
                  <code>pickColor</code>, <code>pickFont</code>, <code>printDialog</code>, <code>aboutDialog</code>.
                </figcaption>
              </figure>
              <CodeBlock label="dialogs + declarative C FFI" code={CODE_FFI} />
            </div>
          </article>

          {/* Daemons, Services & UAC */}
          <article id="daemons-uac" className="doc-section">
            <h2>Daemons, Windows SCM Services &amp; Least-Privilege UAC</h2>
            <p className="section-intro">
              Build headless <code>&lt;daemon&gt;</code> processes (named mutex + tray icon + atomic logs), native SCM{' '}
              <code>&lt;service&gt;</code> binaries, and least-privilege UAC tools with native shield buttons.
            </p>
            <div className="learn-split">
              <CodeBlock label="examples/uac_manager.waml (excerpt)" code={CODE_DAEMON} />
              <figure className="preview-figure">
                <img
                  src="./images/uac-shield-daemon.svg"
                  alt="Waml UAC and Service Manager showing asInvoker least-privilege status, native UAC shield buttons, and Windows tray toast notification"
                  width={560}
                  height={270}
                />
                <figcaption>
                  Apps default to <code>uac=&quot;asInvoker&quot;</code>; static <code>uac=&quot;admin&quot;</code>{' '}
                  triggers compile-time warning <code>W0110</code> advising on-demand <code>uac.elevate()</code>.
                </figcaption>
              </figure>
            </div>
          </article>

          {/* CLI & Signing */}
          <article id="cli" className="doc-section">
            <h2>CLI Flags &amp; Authenticode Code Signing</h2>
            <p className="section-intro">
              Syntax: <code>waml.exe [options] &lt;source.waml&gt; [-o &lt;output.exe&gt;]</code>
            </p>
            <div className="table-wrap">
              <table>
                <thead>
                  <tr>
                    <th>Flag</th>
                    <th>Description</th>
                  </tr>
                </thead>
                <tbody>
                  {CLI_FLAGS.map((item) => (
                    <tr key={item.flag}>
                      <td>
                        <code>{item.flag}</code>
                      </td>
                      <td>{item.desc}</td>
                    </tr>
                  ))}
                </tbody>
              </table>
            </div>
            <h3>Production Code Signing</h3>
            <p className="section-intro">
              Every binary already includes a valid PE32+ CheckSum, <code>VS_VERSION_INFO</code>, ASLR, and DEP/NX, so
              it signs cleanly with Windows SDK <code>signtool.exe</code>:
            </p>
            <CodeBlock label="PowerShell — Sign release binary" code={CODE_SIGN} />
          </article>

          {/* Diagnostics */}
          <article id="diagnostics" className="doc-section">
            <h2>Compile-Time Diagnostics Reference</h2>
            <p className="section-intro">
              27 error codes and 9 warning codes emitted by <code>src/diag.inc</code> using a Toulmin explanation
              structure and x86-64 Levenshtein typo recovery. Under <code>--Werror</code>, any warning aborts emission.
            </p>
            <CodeBlock label="Example Toulmin Diagnostic Output" code={CODE_DIAG} variant="diag" />
            <div className="filter-row" role="group" aria-label="Filter diagnostics">
              {(['all', 'error', 'warning', 'Type & Null', 'HTML', 'JS / DOM'] as DiagFilter[]).map((val) => (
                <button
                  key={val}
                  type="button"
                  className={`filter-btn ${diagFilter === val ? 'active' : ''}`}
                  onClick={() => setDiagFilter(val)}
                >
                  {val === 'all' ? 'All (36)' : val === 'error' ? 'Errors (27)' : val === 'warning' ? 'Warnings (9)' : val}
                </button>
              ))}
            </div>
            <div className="table-wrap">
              <table>
                <thead>
                  <tr>
                    <th>Code</th>
                    <th>Category</th>
                    <th>What It Catches</th>
                  </tr>
                </thead>
                <tbody>
                  {filteredDiags.map((d) => (
                    <tr key={d.code}>
                      <td>
                        <span className={`badge badge-${d.kind}`}>{d.code}</span>
                      </td>
                      <td>{d.category}</td>
                      <td>{d.summary}</td>
                    </tr>
                  ))}
                </tbody>
              </table>
            </div>
          </article>

          {/* Research */}
          <article id="research" className="doc-section">
            <h2>Research Foundation</h2>
            <p className="section-intro">
              Waml&rsquo;s diagnostic formatting, typo recovery, UAC defaults, and daemon lifecycle are grounded in 9
              peer-reviewed systems and compiler usability papers.
            </p>
            <ol className="ref-list">
              {RESEARCH_REFS.map((r) => (
                <li key={r.id} className="ref-item">
                  <span className="ref-num">[{r.id}]</span>
                  <div>
                    <strong>{r.authors}</strong> ({r.year}). <em>{r.title}</em> {r.venue}.
                    <div className="ref-meta">{r.usage}</div>
                  </div>
                </li>
              ))}
            </ol>
          </article>

          {/* FAQ */}
          <article id="faq" className="doc-section">
            <h2>Frequently Asked Questions</h2>
            <p className="section-intro">Direct answers to common questions about Waml v3.0.</p>
            <dl className="faq-list">
              {FAQ_ITEMS.map((item) => (
                <div key={item.q} className="faq-item">
                  <dt>{item.q}</dt>
                  <dd>{item.a}</dd>
                </div>
              ))}
            </dl>
          </article>

          <footer className="site-footer">
            <span>Waml v3.0 · Created by Nader Mahbub Khan</span>
            <div className="footer-links">
              <a href="https://github.com/nadermkhan/waml" target="_blank" rel="noreferrer">
                GitHub
              </a>
              <a href="./llms.txt">llms.txt</a>
              <a href="./llms-full.txt">llms-full.txt</a>
              <a href="./sitemap.xml">sitemap.xml</a>
            </div>
          </footer>
        </main>
      </div>
    </>
  );
}
