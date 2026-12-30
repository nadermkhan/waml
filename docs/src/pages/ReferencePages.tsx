import { useMemo, useState } from 'react';
import { Callout } from '../components/Callout';
import { CodeBlock } from '../components/CodeBlock';
import { CONTROL_DOCS, CONTROL_FAMILIES } from '../data/controlsCatalog';
import { API_NAMESPACES, CLI_FLAGS, CONTROLS, DIAGNOSTICS } from '../data/reference';
import { FAQ_ITEMS } from '../data/site';
import { SNIPPETS, TROUBLESHOOTING_ITEMS } from '../data/troubleshooting';
import type { ControlDocSpec, ControlFamilyId, ControlItem, DiagItem, PageId } from '../types';

interface RefProps {
  pageId: PageId;
}

export function ReferencePages({ pageId }: RefProps) {
  const [ctrlFamily, setCtrlFamily] = useState<'all' | ControlFamilyId>('all');
  const [ctrlQuery, setCtrlQuery] = useState('');
  const [ctrlGroup, setCtrlGroup] = useState<'all' | ControlItem['group']>('all');
  const [apiFilter, setApiFilter] = useState<string>('all');
  const [diagFilter, setDiagFilter] = useState<'all' | 'error' | 'warning' | DiagItem['category']>('all');
  const [diagQuery, setDiagQuery] = useState('');

  const filteredDocControls = useMemo(() => {
    const q = ctrlQuery.trim().toLowerCase();
    return CONTROL_DOCS.filter((c) => {
      if (ctrlFamily !== 'all' && c.family !== ctrlFamily) return false;
      if (!q) return true;
      const hay = [
        c.tag,
        c.name,
        c.aliases.join(' '),
        c.win32Class,
        c.summary,
        c.attributes.map((a) => `${a.name} ${a.desc}`).join(' '),
        c.scriptApi.map((s) => `${s.member} ${s.desc}`).join(' '),
      ]
        .join(' ')
        .toLowerCase();
      return hay.includes(q);
    });
  }, [ctrlFamily, ctrlQuery]);

  const groupedDocFamilies = useMemo(() => {
    const byFamily = new Map<ControlFamilyId, ControlDocSpec[]>();
    for (const c of filteredDocControls) {
      const list = byFamily.get(c.family) ?? [];
      list.push(c);
      byFamily.set(c.family, list);
    }
    return CONTROL_FAMILIES.map((fam) => ({
      family: fam,
      items: byFamily.get(fam.id) ?? [],
    })).filter((g) => g.items.length > 0);
  }, [filteredDocControls]);

  const filteredControls = useMemo(
    () => (ctrlGroup === 'all' ? CONTROLS : CONTROLS.filter((c) => c.group === ctrlGroup)),
    [ctrlGroup],
  );

  const filteredApis = useMemo(
    () => (apiFilter === 'all' ? API_NAMESPACES : API_NAMESPACES.filter((ns) => ns.id === apiFilter)),
    [apiFilter],
  );

  const filteredDiags = useMemo(() => {
    const q = diagQuery.trim().toLowerCase();
    return DIAGNOSTICS.filter((d) => {
      if (diagFilter === 'error' || diagFilter === 'warning') {
        if (d.kind !== diagFilter) return false;
      } else if (diagFilter !== 'all' && d.category !== diagFilter) {
        return false;
      }
      if (!q) return true;
      return `${d.code} ${d.category} ${d.title} ${d.trigger} ${d.fix}`.toLowerCase().includes(q);
    });
  }, [diagFilter, diagQuery]);

  if (pageId === 'ref-controls') {
    return (
      <>
        <section id="schema-overview" className="doc-block">
          <h2>Compile-time attribute validation</h2>
          <p>
            Waml checks every UI tag attribute and script property at compile time. If you place an unsupported
            attribute on a widget (such as <code>shield</code> on a <code>&lt;label&gt;</code>) or call an unsupported
            method (such as <code>.add()</code> on a <code>&lt;button&gt;</code>), the compiler stops with a clear error
            (<code>E0207</code> / <code>E0306</code>) and tells you which controls support it.
          </p>
          <Callout kind="tip">
            Most widgets accept <code>id</code>, optional layout coordinates (<code>x</code>, <code>y</code>,{' '}
            <code>w</code>, <code>h</code>), responsive layout (<code>anchor</code>, <code>flex</code>),{' '}
            <code>visible</code>, and hover tooltips (<code>tip=&quot;...&quot;</code>).
          </Callout>
        </section>

        <section id="component-catalog" className="doc-block">
          <h2>Component catalog (all {CONTROL_DOCS.length} native controls)</h2>
          <p>
            Every Waml control is documented individually below with a <strong>real Windows 11 capture</strong>, a{' '}
            <strong>hand-drawn anatomy doodle</strong> for its family, Do/Don&apos;t usage guidance, runnable code,
            attributes, script API, events, and keyboard behavior.
          </p>

          <div className="ctrl-toolbar">
            <div className="chip-row" role="group" aria-label="Filter controls by family">
              <button
                type="button"
                className={`filter-btn ${ctrlFamily === 'all' ? 'active' : ''}`}
                onClick={() => setCtrlFamily('all')}
              >
                All ({CONTROL_DOCS.length})
              </button>
              {CONTROL_FAMILIES.map((fam) => {
                const count = CONTROL_DOCS.filter((c) => c.family === fam.id).length;
                return (
                  <button
                    key={fam.id}
                    type="button"
                    className={`filter-btn ${ctrlFamily === fam.id ? 'active' : ''}`}
                    onClick={() => setCtrlFamily(fam.id)}
                  >
                    {fam.shortTitle} ({count})
                  </button>
                );
              })}
            </div>
            <label className="ctrl-search-wrap">
              <span className="sr-only">Filter controls</span>
              <input
                type="search"
                className="diag-search"
                value={ctrlQuery}
                onChange={(e) => setCtrlQuery(e.target.value)}
                placeholder="Filter by tag, alias, Win32 class, attribute, or method (e.g. toggle, checkboxes, DTM)..."
              />
            </label>
          </div>

          <div className="ctrl-jump-grid" aria-label="Quick jump to individual controls">
            {filteredDocControls.map((c) => (
              <a
                key={c.id}
                href={`#/reference/controls?h=${c.id}`}
                className="ctrl-jump-chip"
                onClick={(e) => {
                  e.preventDefault();
                  document.getElementById(c.id)?.scrollIntoView({ behavior: 'smooth', block: 'start' });
                }}
              >
                <code>{c.tag}</code>
                <span>{c.name}</span>
              </a>
            ))}
          </div>

          {groupedDocFamilies.length === 0 && (
            <Callout kind="note" title="No controls matched">
              No control matched <code>{ctrlQuery}</code>. Try clearing the search or switching back to{' '}
              <strong>All ({CONTROL_DOCS.length})</strong>.
            </Callout>
          )}

          {groupedDocFamilies.map(({ family, items }) => (
            <div key={family.id} id={`family-${family.id}`} className="ctrl-family-block">
              <div className="ctrl-family-head">
                <div>
                  <h3>{family.title}</h3>
                  <p className="muted">{family.summary}</p>
                </div>
                <span className="meta-pill">{items.length} controls</span>
              </div>

              <figure className="doc-figure doodle-figure">
                <img src={family.doodle} alt={family.doodleAlt} loading="lazy" />
                <figcaption>
                  <strong>Anatomy &amp; Mental Model:</strong> {family.doodleCaption}
                </figcaption>
              </figure>

              <div className="ctrl-card-stack">
                {items.map((ctrl) => (
                  <article key={ctrl.id} id={ctrl.id} className="ctrl-spec-card">
                    <header className="ctrl-spec-head">
                      <div className="ctrl-spec-title">
                        <h4>
                          <code>{ctrl.tag}</code> — {ctrl.name}
                        </h4>
                        {ctrl.aliases.length > 0 && (
                          <div className="ctrl-alias-row">
                            <span className="muted">Aliases:</span>{' '}
                            {ctrl.aliases.map((a) => (
                              <code key={a} className="pill-code">
                                {a}
                              </code>
                            ))}
                          </div>
                        )}
                      </div>
                      <span className="meta-pill" title="Native Win32 Window Class">
                        {ctrl.win32Class}
                      </span>
                    </header>

                    <p className="ctrl-spec-summary">{ctrl.summary}</p>

                    <div className="ctrl-visual-grid">
                      <figure className="ctrl-specimen-stage">
                        <div className="ctrl-specimen-canvas">
                          <img src={ctrl.picture} alt={ctrl.pictureAlt} loading="lazy" />
                        </div>
                        <figcaption>Real Windows 11 capture (Common Controls v6 + Per-Monitor DPI v2)</figcaption>
                      </figure>

                      <div className="ctrl-guidelines">
                        <div className="guideline-box guideline-do">
                          <strong>When to use</strong>
                          <ul className="compact-list">
                            {ctrl.whenToUse.map((tip) => (
                              <li key={tip}>{tip}</li>
                            ))}
                          </ul>
                        </div>
                        <div className="guideline-box guideline-dont">
                          <strong>Avoid when</strong>
                          <ul className="compact-list">
                            {ctrl.avoidWhen.map((tip) => (
                              <li key={tip}>{tip}</li>
                            ))}
                          </ul>
                        </div>
                      </div>
                    </div>

                    <CodeBlock label={ctrl.exampleLabel} code={ctrl.exampleCode} />

                    <div className="ctrl-spec-tables">
                      <div>
                        <h5>Attributes (compile-time checked via E0207)</h5>
                        <div className="table-wrap">
                          <table>
                            <thead>
                              <tr>
                                <th>Attribute</th>
                                <th>Type</th>
                                <th>Default</th>
                                <th>Behavior</th>
                              </tr>
                            </thead>
                            <tbody>
                              {ctrl.attributes.map((a) => (
                                <tr key={a.name}>
                                  <td><code>{a.name}</code></td>
                                  <td><code>{a.type}</code></td>
                                  <td>{a.defaultVal}</td>
                                  <td>{a.desc}</td>
                                </tr>
                              ))}
                            </tbody>
                          </table>
                        </div>
                      </div>

                      {ctrl.scriptApi.length > 0 && (
                        <div>
                          <h5>Script properties &amp; methods</h5>
                          <div className="table-wrap">
                            <table>
                              <thead>
                                <tr>
                                  <th>Member</th>
                                  <th>Returns</th>
                                  <th>Description</th>
                                </tr>
                              </thead>
                              <tbody>
                                {ctrl.scriptApi.map((s) => (
                                  <tr key={s.member}>
                                    <td><code>{s.member}</code></td>
                                    <td><code>{s.returns}</code></td>
                                    <td>{s.desc}</td>
                                  </tr>
                                ))}
                              </tbody>
                            </table>
                          </div>
                        </div>
                      )}

                      {ctrl.events.length > 0 && (
                        <div>
                          <h5>Events</h5>
                          <div className="table-wrap">
                            <table>
                              <thead>
                                <tr>
                                  <th>Event</th>
                                  <th>Win32 Trigger</th>
                                </tr>
                              </thead>
                              <tbody>
                                {ctrl.events.map((ev) => (
                                  <tr key={ev.name}>
                                    <td><code>{ev.name}</code></td>
                                    <td>{ev.trigger}</td>
                                  </tr>
                                ))}
                              </tbody>
                            </table>
                          </div>
                        </div>
                      )}
                    </div>

                    <div className="ctrl-kb-bar">
                      <strong>Keyboard, DPI &amp; Theme:</strong> {ctrl.keyboard}
                    </div>
                  </article>
                ))}
              </div>
            </div>
          ))}
        </section>

        <section id="controls-table" className="doc-block">
          <h2>Compact quick-reference matrix</h2>
          <div className="chip-row" role="group" aria-label="Filter controls by category">
            {(
              [
                ['all', `All (${CONTROLS.length})`],
                ['root', `App Roots (${CONTROLS.filter((c) => c.group === 'root').length})`],
                ['standard', `Standard Controls (${CONTROLS.filter((c) => c.group === 'standard').length})`],
                ['comctl6', `Rich Windows Controls (${CONTROLS.filter((c) => c.group === 'comctl6').length})`],
                ['graphics', `Images & 2D Canvas (${CONTROLS.filter((c) => c.group === 'graphics').length})`],
              ] as const
            ).map(([val, label]) => (
              <button
                key={val}
                type="button"
                className={`filter-btn ${ctrlGroup === val ? 'active' : ''}`}
                onClick={() => setCtrlGroup(val)}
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
                  <th>What it renders</th>
                  <th>Script API</th>
                  <th>Supported Attributes</th>
                </tr>
              </thead>
              <tbody>
                {filteredControls.map((c) => (
                  <tr key={c.tag}>
                    <td><code>{c.tag}</code></td>
                    <td>{c.aliases}</td>
                    <td>{c.description}</td>
                    <td><code>{c.scriptApi}</code></td>
                    <td>{c.attrs}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </section>

        <section id="input-types" className="doc-block">
          <h2>Supported &lt;input type=&quot;...&quot;&gt; values</h2>
          <p>
            <code>&lt;input&gt;</code> accepts nine <code>type</code> values: <code>text</code> (default),{' '}
            <code>password</code>, <code>checkbox</code>, <code>radio</code>, <code>range</code>, <code>date</code>,{' '}
            <code>time</code>, <code>button</code>, and <code>number</code>. Attributes can be written in any order
            (for example <code>&lt;input checked type=&quot;checkbox&quot; /&gt;</code>).
          </p>
        </section>
      </>
    );
  }

  if (pageId === 'ref-api') {
    return (
      <section id="api-browser" className="doc-block">
        <h2>Browse APIs by namespace</h2>
        <p>
          Filter by namespace to look up signatures, parameters, return values, and usage examples. Unused libraries
          are omitted automatically from your compiled executable.
        </p>
        <div className="chip-row" role="group" aria-label="Filter API namespaces">
          <button
            type="button"
            className={`filter-btn ${apiFilter === 'all' ? 'active' : ''}`}
            onClick={() => setApiFilter('all')}
          >
            All namespaces ({API_NAMESPACES.length})
          </button>
          {API_NAMESPACES.map((ns) => (
            <button
              key={ns.id}
              type="button"
              className={`filter-btn ${apiFilter === ns.id ? 'active' : ''}`}
              onClick={() => setApiFilter(ns.id)}
            >
              {ns.name}
            </button>
          ))}
        </div>

        <div className="api-stack">
          {filteredApis.map((ns) => (
            <div key={ns.id} id={`ns-${ns.id}`} className="api-ns-card">
              <div className="api-ns-head">
                <div>
                  <h3>{ns.name}</h3>
                  <p className="muted-sm">{ns.header}</p>
                </div>
              </div>
              <p className="api-ns-summary">{ns.summary}</p>
              <div className="api-symbol-list">
                {ns.symbols.map((sym) => (
                  <div key={sym.name} className="api-symbol">
                    <div className="api-sig-row">
                      <code className="api-sig">{sym.signature}</code>
                      <span className="api-ret">returns {sym.returns}</span>
                    </div>
                    <p className="api-desc">{sym.summary}</p>
                    {sym.params && sym.params.length > 0 && (
                      <ul className="api-params">
                        {sym.params.map((p) => (
                          <li key={p.name}>
                            <code>{p.name}: {p.type}</code> ({p.required ? 'required' : 'optional'}) — {p.desc}
                          </li>
                        ))}
                      </ul>
                    )}
                    {sym.notes && <p className="api-note">Tip: {sym.notes}</p>}
                    {sym.example && <CodeBlock label={sym.name} code={sym.example} />}
                  </div>
                ))}
              </div>
            </div>
          ))}
        </div>
      </section>
    );
  }

  if (pageId === 'ref-cli') {
    return (
      <>
        <section id="cli-flags" className="doc-block">
          <h2>waml.exe command-line options</h2>
          <p>
            Usage: <code>waml [options] &lt;source.waml&gt; [-o &lt;output.exe&gt;]</code>. Typoed flags are rejected
            with an error instead of being treated as output filenames.
          </p>
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Flag</th>
                  <th>Default</th>
                  <th>Description</th>
                </tr>
              </thead>
              <tbody>
                {CLI_FLAGS.map((f) => (
                  <tr key={f.flag}>
                    <td><code>{f.flag}</code></td>
                    <td><code>{f.defaultVal}</code></td>
                    <td>{f.desc}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </section>

        <section id="vscode-ext" className="doc-block">
          <h2>VS Code extension (vscode-waml)</h2>
          <p>
            Provides syntax highlighting, live diagnostics while typing, Quick Fix lightbulbs for typos, hover docs,
            autocomplete for control IDs and struct fields, Compile (<code>Ctrl+Shift+B</code>), and Build &amp; Run (
            <code>F5</code>).
          </p>
          <CodeBlock label="Install vscode-waml" code={SNIPPETS.installVscode} />
        </section>

        <section id="json-protocol" className="doc-block">
          <h2>Editor integration (--check --json)</h2>
          <p>
            Building editor plugins or CI checks? Run <code>waml --check --json app.waml</code> to receive structured
            JSON containing diagnostics, declared controls, structs, functions, and symbols without writing an{' '}
            <code>.exe</code> to disk.
          </p>
          <CodeBlock label="Check without compiling" code={SNIPPETS.jsonCheck} />
        </section>

        <section id="code-signing" className="doc-block">
          <h2>Signing release builds with signtool.exe</h2>
          <p>
            Compiled executables include valid Windows version metadata, manifests, and PE checksums, so you can sign
            them directly for distribution with Windows SDK <code>signtool.exe</code>:
          </p>
          <CodeBlock label="PowerShell — Sign release executable" code={SNIPPETS.signing} />
        </section>
      </>
    );
  }

  if (pageId === 'ref-diagnostics') {
    return (
      <>
        <section id="diag-format" className="doc-block">
          <h2>Reading Waml compiler messages</h2>
          <p>
            Every error and warning highlights the exact line and token, suggests likely typos (
            <code>did you mean &apos;...&apos;?</code>), and prints a concrete fix hint:
          </p>
          <CodeBlock label="Example compiler diagnostic" code={SNIPPETS.diagSample} variant="diag" />
        </section>

        <section id="diag-catalog" className="doc-block">
          <h2>Filterable diagnostic code table</h2>
          <div className="diag-controls">
            <div className="chip-row" role="group" aria-label="Filter diagnostics">
              {(
                [
                  ['all', 'All (40)'],
                  ['error', 'Errors (31)'],
                  ['warning', 'Warnings (9)'],
                  ['Syntax', 'Syntax'],
                  ['Markup', 'Markup'],
                  ['Types & Script', 'Types & Script'],
                  ['Modules & Assets', 'Modules & Assets'],
                ] as const
              ).map(([val, label]) => (
                <button
                  key={val}
                  type="button"
                  className={`filter-btn ${diagFilter === val ? 'active' : ''}`}
                  onClick={() => setDiagFilter(val)}
                >
                  {label}
                </button>
              ))}
            </div>
            <label htmlFor="diag-inline-filter" className="sr-only">
              Filter diagnostics by code or keyword
            </label>
            <input
              id="diag-inline-filter"
              type="search"
              className="inline-filter-input"
              placeholder="Filter codes (e.g. E0207, defer, null, W0110)..."
              value={diagQuery}
              onChange={(e) => setDiagQuery(e.target.value)}
            />
          </div>
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Code</th>
                  <th>Category</th>
                  <th>Title</th>
                  <th>Cause &amp; How to Fix</th>
                </tr>
              </thead>
              <tbody>
                {filteredDiags.map((d) => (
                  <tr key={d.code}>
                    <td>
                      <span className={`badge badge-${d.kind}`}>{d.code}</span>
                    </td>
                    <td>{d.category}</td>
                    <td><code>{d.title}</code></td>
                    <td>
                      <div>{d.trigger}</div>
                      <div className="muted-sm">Fix: {d.fix}</div>
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        </section>
      </>
    );
  }

  if (pageId === 'troubleshooting') {
    return (
      <>
        {TROUBLESHOOTING_ITEMS.map((item) => (
          <section key={item.id} id={item.id} className="doc-block ts-card">
            <div className="ts-head">
              <h2>{item.symptom}</h2>
              {item.code && <span className="badge badge-error">{item.code}</span>}
            </div>
            <h3>Common causes</h3>
            <ul>
              {item.causes.map((c) => (
                <li key={c}>{c}</li>
              ))}
            </ul>
            <h3>How to check</h3>
            <p>{item.diagnose}</p>
            <h3>Fix</h3>
            <p>{item.fix}</p>
            {item.snippet && <CodeBlock label={item.snippet.label} code={item.snippet.code} />}
            <Callout kind="tip" title="Verify">
              {item.verify}
            </Callout>
          </section>
        ))}
      </>
    );
  }

  // faq
  return (
    <>
      <section id="faq-list" className="doc-block">
        <h2>Frequently asked questions</h2>
        <dl className="faq-dl">
          {FAQ_ITEMS.map((item) => (
            <div key={item.q} className="faq-card">
              <dt>{item.q}</dt>
              <dd>{item.a}</dd>
            </div>
          ))}
        </dl>
      </section>

      <section id="compatibility" className="doc-block">
        <h2>System requirements</h2>
        <ul>
          <li><strong>Operating System:</strong> 64-bit Windows (Windows 10 or Windows 11 recommended for Per-Monitor DPI v2, built-in SQLite3, and Windows 11 Dark Mode).</li>
          <li><strong>Developer machine:</strong> Only <code>waml.exe</code> (plus optional VS Code with <code>vscode-waml</code>). No C compiler, SDK, or Node.js required to build Waml apps.</li>
          <li><strong>End-user machine:</strong> Zero dependencies — distribute your compiled <code>.exe</code> directly.</li>
        </ul>
      </section>

      <section id="internals-link" className="doc-block">
        <h2>Compiler internals and contributing</h2>
        <p>
          Curious about how the compiler works under the hood, or want to contribute to the language itself? The
          repository includes dedicated contributor documentation on GitHub:
        </p>
        <ul>
          <li>
            <a href="https://github.com/nadermkhan/waml/blob/main/manual/architecture.md" target="_blank" rel="noreferrer">
              Compiler Architecture &amp; PE64 Binary Format ↗
            </a>
          </li>
          <li>
            <a href="https://github.com/nadermkhan/waml/blob/main/manual/runtime-and-memory.md" target="_blank" rel="noreferrer">
              Runtime, Memory &amp; Concurrency Internals ↗
            </a>
          </li>
          <li>
            <a href="https://github.com/nadermkhan/waml/blob/main/manual/research.md" target="_blank" rel="noreferrer">
              Research Bibliography (29 Peer-Reviewed Papers) ↗
            </a>
          </li>
        </ul>
      </section>
    </>
  );
}
