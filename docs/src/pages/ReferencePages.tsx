import { useMemo, useState } from 'react';
import { Callout } from '../components/Callout';
import { CodeBlock } from '../components/CodeBlock';
import { API_NAMESPACES, CLI_FLAGS, CONTROLS, DIAGNOSTICS } from '../data/reference';
import { FAQ_ITEMS } from '../data/site';
import { SNIPPETS, TROUBLESHOOTING_ITEMS } from '../data/troubleshooting';
import type { ControlItem, DiagItem, PageId } from '../types';

interface RefProps {
  pageId: PageId;
}

export function ReferencePages({ pageId }: RefProps) {
  const [ctrlGroup, setCtrlGroup] = useState<'all' | ControlItem['group']>('all');
  const [apiFilter, setApiFilter] = useState<string>('all');
  const [diagFilter, setDiagFilter] = useState<'all' | 'error' | 'warning' | DiagItem['category']>('all');
  const [diagQuery, setDiagQuery] = useState('');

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
            <code>w</code>, <code>h</code>), responsive layout (<code>anchor</code>, <code>flex</code>), and hover
            tooltips (<code>tip=&quot;...&quot;</code>).
          </Callout>
        </section>

        <section id="controls-table" className="doc-block">
          <h2>Filterable controls table</h2>
          <div className="chip-row" role="group" aria-label="Filter controls by category">
            {(
              [
                ['all', `All (${CONTROLS.length})`],
                ['root', 'App Roots (3)'],
                ['standard', 'Standard Controls (12)'],
                ['comctl6', 'Rich Windows Controls (12)'],
                ['graphics', 'Images & 2D Canvas (2)'],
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
            <code>&lt;input&gt;</code> accepts seven <code>type</code> values: <code>text</code> (default),{' '}
            <code>password</code>, <code>checkbox</code>, <code>radio</code>, <code>range</code>, <code>date</code>,
            and <code>button</code>. Attributes can be written in any order (for example{' '}
            <code>&lt;input checked type=&quot;checkbox&quot; /&gt;</code>).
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
