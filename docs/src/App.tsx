import { useEffect, useMemo, useRef, useState } from 'react';
import { CodeBlock } from './components/CodeBlock';
import {
  CLI_FLAGS,
  CODE_BUILD,
  CODE_DAEMON,
  CODE_DIAG,
  CODE_FFI,
  CODE_HELLO,
  CODE_TYPES,
  CONTROLS,
  DIAGNOSTICS,
  FAQ_ITEMS,
  NAV_ITEMS,
  RESEARCH_REFS,
  SPECS,
} from './data';

type DiagFilter = 'all' | 'error' | 'warning' | 'Type & Null' | 'HTML' | 'JS / DOM';
type ControlFilter = 'all' | 'root' | 'standard' | 'comctl6';

export default function App() {
  const [activeId, setActiveId] = useState('overview');
  const [menuOpen, setMenuOpen] = useState(false);
  const [query, setQuery] = useState('');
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
      { rootMargin: '-20% 0px -65% 0px' },
    );
    sections.forEach((s) => obs.observe(s));
    return () => obs.disconnect();
  }, []);

  const searchResults = useMemo(() => {
    const q = query.trim().toLowerCase();
    if (!q) return [];
    const hits: { tag: string; label: string; href: string }[] = [];
    for (const c of CONTROLS) {
      if (`${c.tag} ${c.aliases} ${c.win32} ${c.attrs}`.toLowerCase().includes(q)) {
        hits.push({ tag: 'Control', label: `${c.tag} — ${c.win32}`, href: '#controls' });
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
            <span className="brand-ver">v3.0</span>
          </a>
        </div>
        <div className="topbar-right">
          <div className="search-box">
            <input
              ref={searchRef}
              type="search"
              className="search-input"
              placeholder="Search flags, tags, E0301..."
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
                  <code>E0315</code>, <code>--uac</code>, or <code>DPI</code>.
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

          {/* Overview / Asymmetric Masthead */}
          <section id="overview" className="masthead">
            <div>
              <p className="eyebrow">Native Win32 Compiler Manual · FASM x86-64</p>
              <h1>HTML &amp; JS compiled directly to 28–39 KB Win32 executables.</h1>
              <p className="lead">
                Waml v3.0 turns beginner-friendly <code>.waml</code> markup and JavaScript/TypeScript-like scripts into
                standalone Windows x86-64 PE64 binaries with Common Controls v6, Per-Monitor DPI v2, and full UTF-16LE
                Unicode. No Electron. No WebView. No linker. Created by <strong>Nader Mahbub Khan</strong>.
              </p>
              <div className="cta-row">
                <a className="btn-primary" href="#quickstart">
                  Quick Start
                </a>
                <a className="btn-secondary" href="#diagnostics">
                  Browse 36 Diagnostics
                </a>
                <a className="btn-secondary" href="https://github.com/nadermkhan/waml" target="_blank" rel="noreferrer">
                  View Source
                </a>
              </div>
            </div>
            <div>
              <CodeBlock label="toulmin diagnostic output (src/diag.inc)" code={CODE_DIAG} variant="diag" />
            </div>
          </section>

          <div className="specs-grid" aria-label="Verified compiler specifications">
            {SPECS.map((s) => (
              <div key={s.label} className="spec-cell">
                <div className="spec-label">{s.label}</div>
                <div className="spec-val">{s.value}</div>
                <div className="spec-note">{s.note}</div>
              </div>
            ))}
          </div>

          {/* Quick Start */}
          <article id="quickstart" className="doc-section">
            <h2>Quick Start</h2>
            <p className="section-intro">
              Write a single <code>.waml</code> file combining HTML controls and a <code>&lt;script&gt;</code> block,
              then compile straight to a hardened PE64 executable.
            </p>
            <CodeBlock label="examples/hello.waml" code={CODE_HELLO} />
            <CodeBlock label="PowerShell" code={CODE_BUILD} />
          </article>

          {/* CLI */}
          <article id="cli" className="doc-section">
            <h2>CLI Options</h2>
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
          </article>

          {/* Controls */}
          <article id="controls" className="doc-section">
            <h2>HTML Controls &amp; Auto-Layout</h2>
            <p className="section-intro">
              All coordinates (<code>x</code>, <code>y</code>, <code>w</code>, <code>h</code>, and window height) are
              optional. Use <code>&lt;row&gt;</code>, <code>&lt;col&gt;</code>, <code>&lt;div&gt;</code>,{' '}
              <code>&lt;section&gt;</code>, <code>&lt;form&gt;</code>, and <code>&lt;br /&gt;</code> for automatic
              stacking. Windows default to non-resizable; add <code>resizable=&quot;true&quot;</code> to opt in.
            </p>
            <div className="filter-row" role="group" aria-label="Filter HTML controls">
              {(
                [
                  ['all', 'All'],
                  ['root', 'Roots'],
                  ['standard', 'Standard Win32'],
                  ['comctl6', 'Common Controls v6'],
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
                    <th>Key Attributes</th>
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
                      <td>{c.attrs}</td>
                    </tr>
                  ))}
                </tbody>
              </table>
            </div>
          </article>

          {/* Script & Types */}
          <article id="script" className="doc-section">
            <h2>Script, Static Types, Null Safety &amp; Modules</h2>
            <p className="section-intro">
              Optional TypeScript-style annotations (<code>int</code>, <code>string</code>, <code>bool</code>,{' '}
              <code>array</code>, <code>map</code>, <code>ptr</code>), nullable types (<code>T?</code>) with{' '}
              <code>??</code> unwrapping, namespaced imports, dynamic collections, and tracked <code>mem.*</code>{' '}
              allocation.
            </p>
            <CodeBlock label="types, null safety, modules & mem.*" code={CODE_TYPES} />
            <div className="two-col">
              <div className="panel">
                <h3>DOM Properties &amp; Methods</h3>
                <ul>
                  <li>
                    <code>ctrl.text</code>, <code>ctrl.value</code>, <code>ctrl.checked</code>, <code>ctrl.index</code>
                  </li>
                  <li>
                    <code>window.title</code>, <code>str.length</code>
                  </li>
                  <li>
                    <code>list.add()</code>, <code>remove()</code>, <code>clear()</code>
                  </li>
                  <li>
                    <code>show()</code>, <code>hide()</code>, <code>enable()</code>, <code>disable()</code>,{' '}
                    <code>focus()</code>, <code>tip()</code>
                  </li>
                </ul>
              </div>
              <div className="panel">
                <h3>Null Safety Guarantees</h3>
                <ul>
                  <li>
                    <code>E0315</code> blocks assigning <code>null</code> to any non-nullable binding or parameter.
                  </li>
                  <li>
                    <code>E0316</code> blocks dereferencing <code>T?</code> values without <code>??</code> or a null
                    check.
                  </li>
                  <li>
                    Namespaced imports check parameter types, return types, and arity at compile time.
                  </li>
                </ul>
              </div>
            </div>
          </article>

          {/* Dialogs & FFI */}
          <article id="ffi-dialogs" className="doc-section">
            <h2>Native Dialog Suite &amp; C FFI</h2>
            <p className="section-intro">
              Every built-in dialog invokes native Win32 common dialogs directly. For external C libraries, declare
              type-checked <code>extern</code> trampolines (up to 8 arguments) or use dynamic <code>ffi.*</code>.
            </p>
            <div className="two-col">
              <div className="panel">
                <h3>Alerts &amp; Confirmations</h3>
                <p>
                  <code>alert</code>, <code>info</code>, <code>warn</code>, <code>error</code>, <code>confirm</code>,{' '}
                  <code>confirmCancel</code>, <code>retryCancel</code>, <code>msgBox</code>
                </p>
              </div>
              <div className="panel">
                <h3>Input &amp; System Common Dialogs</h3>
                <p>
                  <code>prompt</code> (modal DPI-scaled), <code>openFile</code>, <code>saveFile</code>,{' '}
                  <code>pickFolder</code>, <code>pickColor</code>, <code>pickFont</code>, <code>printDialog</code>,{' '}
                  <code>aboutDialog</code>
                </p>
              </div>
            </div>
            <CodeBlock label="examples/ffi_test.waml (excerpt)" code={CODE_FFI} />
          </article>

          {/* Daemons & UAC */}
          <article id="daemons-uac" className="doc-section">
            <h2>Daemons, Windows SCM Services &amp; Least-Privilege UAC</h2>
            <p className="section-intro">
              Grounded in Saltzer &amp; Schroeder (1975), Motiee et al. (2010), and Candea et al. (2004): default{' '}
              <code>asInvoker</code> manifests, compile-time <code>W0110</code> warnings on static admin elevation,{' '}
              <code>&lt;button shield&gt;</code>, and crash-isolated headless processes.
            </p>
            <CodeBlock label="examples/daemon_demo.waml (excerpt)" code={CODE_DAEMON} />
            <div className="two-col">
              <div className="panel">
                <h3>Daemon &amp; SCM APIs</h3>
                <p>
                  <code>daemon.singleInstance(mutex)</code>, <code>daemon.tray(tip)</code>,{' '}
                  <code>daemon.notify(title, msg)</code>, <code>daemon.log(path, line)</code>,{' '}
                  <code>daemon.install(name, display)</code>, <code>daemon.uninstall(name)</code>,{' '}
                  <code>daemon.isService()</code>
                </p>
              </div>
              <div className="panel">
                <h3>UAC Elevation APIs</h3>
                <p>
                  <code>uac.isElevated()</code> inspects the token via <code>TokenElevation</code>.{' '}
                  <code>uac.elevate([args])</code> and <code>uac.runAs(exe [, args])</code> trigger on-demand Windows
                  consent prompts via <code>ShellExecuteA(..., &quot;runas&quot;, ...)</code>.
                </p>
              </div>
            </div>
          </article>

          {/* Diagnostics */}
          <article id="diagnostics" className="doc-section">
            <h2>Compile-Time Diagnostics Reference</h2>
            <p className="section-intro">
              27 error codes and 9 warning codes emitted by <code>src/diag.inc</code>. Under <code>--Werror</code>,
              any warning aborts emission so broken binaries are never written.
            </p>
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
              Waml&rsquo;s diagnostic formatting, typo recovery, UAC defaults, and daemon lifecycle are informed by 9
              peer-reviewed systems and compiler usability references.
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
            <p className="section-intro">Direct answers to common technical questions about Waml v3.0.</p>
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
