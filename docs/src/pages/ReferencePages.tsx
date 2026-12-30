import { useMemo, useState } from 'react';
import { Callout } from '../components/Callout';
import { CodeBlock } from '../components/CodeBlock';
import { API_NAMESPACES, CLI_FLAGS, CONTROLS, DIAGNOSTICS, RESEARCH_REFS } from '../data/reference';
import { FAQ_ITEMS } from '../data/site';
import { SNIPPETS, TROUBLESHOOTING_ITEMS } from '../data/troubleshooting';
import type { ControlItem, DiagItem, PageId, ResearchRef } from '../types';

interface RefProps {
  pageId: PageId;
}

export function ReferencePages({ pageId }: RefProps) {
  const [ctrlGroup, setCtrlGroup] = useState<'all' | ControlItem['group']>('all');
  const [apiFilter, setApiFilter] = useState<string>('all');
  const [diagFilter, setDiagFilter] = useState<'all' | 'error' | 'warning' | DiagItem['category']>('all');
  const [diagQuery, setDiagQuery] = useState('');
  const [refArea, setRefArea] = useState<'all' | ResearchRef['area']>('all');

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

  const filteredRefs = useMemo(
    () => (refArea === 'all' ? RESEARCH_REFS : RESEARCH_REFS.filter((r) => r.area === refArea)),
    [refArea],
  );

  if (pageId === 'ref-controls') {
    return (
      <>
        <section id="schema-overview" className="doc-block">
          <h2>Compile-time 17-bit capability validation (E0207)</h2>
          <p>
            <code>src/html_parser.inc</code> validates every attribute against a 17-bit per-control bitmask (
            <code>ctrl_attr_caps</code>) after resolving <code>&lt;input type=&quot;...&quot;&gt;</code>, so attribute
            order never matters (<code>&lt;input checked type=&quot;checkbox&quot; /&gt;</code> passes;{' '}
            <code>&lt;label shield&gt;</code> fails with <code>E0207</code>). Script-side member access is checked by
            matching control-kind rules (<code>E0306</code>).
          </p>
          <Callout kind="important">
            All 26 widgets also support the base layout attributes (<code>id</code>, <code>x/y/w/h</code>,{' '}
            <code>anchor</code>, <code>flex</code>, <code>tip</code>) except auto-docked <code>&lt;statusbar&gt;</code>{' '}
            and auto-buddied <code>&lt;spinner&gt;</code>.
          </Callout>
        </section>

        <section id="controls-table" className="doc-block">
          <h2>Filterable controls reference</h2>
          <div className="chip-row" role="group" aria-label="Filter controls by category">
            {(
              [
                ['all', `All (${CONTROLS.length})`],
                ['root', 'Roots (3)'],
                ['standard', 'Standard Win32 (12)'],
                ['comctl6', 'Common Controls v6 (12)'],
                ['graphics', '2D Graphics (2)'],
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
                  <th>#</th>
                  <th>Tag</th>
                  <th>Aliases</th>
                  <th>Win32 Class</th>
                  <th>Script API</th>
                  <th>Allowed Attributes</th>
                </tr>
              </thead>
              <tbody>
                {filteredControls.map((c) => (
                  <tr key={c.tag}>
                    <td><code>{c.num}</code></td>
                    <td><code>{c.tag}</code></td>
                    <td>{c.aliases}</td>
                    <td><code>{c.win32}</code></td>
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
            and <code>button</code>. Any other value fails at compile time with <code>E0206</code> and a Levenshtein
            suggestion.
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
          Every runtime namespace is tree-shaken at compile time. Filter by namespace to inspect exact signatures,
          return types, parameters, and threading or memory constraints.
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
                <code className="pill-code">{ns.runtimeFile}</code>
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
                    {sym.notes && <p className="api-note">Note: {sym.notes}</p>}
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
            Usage: <code>waml.exe [options] &lt;source.waml&gt; [-o &lt;output.exe&gt;]</code>. Unrecognized flags and
            unexpected positional arguments abort with a non-zero exit code instead of silently becoming output paths.
          </p>
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Flag</th>
                  <th>Default</th>
                  <th>Behavior</th>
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

        <section id="json-protocol" className="doc-block">
          <h2>Structured JSON output (--check --json)</h2>
          <p>
            <code>waml.exe --check --json file.waml</code> runs the full parser, schema, type, null, and optimization
            pipeline without touching disk and prints a single JSON object consumed directly by <code>vscode-waml</code>:
          </p>
          <CodeBlock label="waml.exe --check --json output" code={SNIPPETS.jsonCheck} />
        </section>

        <section id="vscode-ext" className="doc-block">
          <h2>VS Code extension (vscode-waml)</h2>
          <p>
            <code>vscode-waml/</code> has zero runtime dependencies and delegates diagnostics, 17-bit control attribute
            completions, struct fields, inferred symbols, Quick Fixes, Compile (<code>Ctrl+Shift+B</code>), and Build
            &amp; Run (<code>F5</code>) straight to <code>waml.exe --check --json</code>.
          </p>
          <CodeBlock
            label="PowerShell — Test and install vscode-waml"
            code={`cd vscode-waml\nnpm install\nnpm test\nnpm run package\ncode --install-extension waml-lang-3.0.0.vsix`}
          />
        </section>

        <section id="code-signing" className="doc-block">
          <h2>Authenticode signing with signtool.exe</h2>
          <p>
            Emitted PE64 binaries include a valid RFC 1071 PE32+ CheckSum, <code>VS_VERSION_INFO</code>,{' '}
            <code>RT_MANIFEST</code>, ASLR, and DEP/NX so they sign cleanly with the Windows SDK:
          </p>
          <CodeBlock label="PowerShell — Sign release binary" code={SNIPPETS.signing} />
        </section>
      </>
    );
  }

  if (pageId === 'ref-diagnostics') {
    return (
      <>
        <section id="toulmin-format" className="doc-block">
          <h2>Toulmin single-line output and Levenshtein scaling</h2>
          <p>
            <code>src/diag.inc</code> formats every diagnostic around a single offending line, token-aligned caret span,
            module-accurate filename/line attribution, and length-scaled Wagner-Fischer Levenshtein suggestions (
            <code>len &lt;= 1</code>: disabled; <code>2..3</code>: dist 1; <code>4..6</code>: dist 2; <code>&gt;= 7</code>:
            dist 3; struct fields scoped exclusively to the target struct).
          </p>
          <CodeBlock label="Toulmin diagnostic example (E0207)" code={SNIPPETS.toulminDiag} variant="diag" />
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
                  ['Lexer', 'Lexer'],
                  ['Markup & Schema', 'Markup & Schema'],
                  ['Script & Types', 'Script & Types'],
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
              Filter diagnostics by code or message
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
                  <th>Trigger &amp; Fix</th>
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
            <h3>Likely causes</h3>
            <ul>
              {item.causes.map((c) => (
                <li key={c}>{c}</li>
              ))}
            </ul>
            <h3>Diagnose</h3>
            <p>{item.diagnose}</p>
            <h3>Corrective action</h3>
            <p>{item.fix}</p>
            {item.snippet && <CodeBlock label={item.snippet.label} code={item.snippet.code} />}
            <Callout kind="tip" title="Verify fix">
              {item.verify}
            </Callout>
          </section>
        ))}
      </>
    );
  }

  if (pageId === 'research') {
    const areas: ResearchRef['area'][] = [
      'Diagnostics & IDE',
      'Optimization & Compaction',
      'Types & DSL Safety',
      'Memory & Concurrency',
      'GUI & Reactivity',
      'Security, Daemons & Parsing',
    ];
    return (
      <section id="research-filter" className="doc-block">
        <h2>Filter papers by engineering area</h2>
        <p>
          Every major subsystem in Waml maps directly to published computer science research. Filter by engineering area
          to inspect the citation, design decision, and implementing source file.
        </p>
        <div className="chip-row" role="group" aria-label="Filter research areas">
          <button
            type="button"
            className={`filter-btn ${refArea === 'all' ? 'active' : ''}`}
            onClick={() => setRefArea('all')}
          >
            All ({RESEARCH_REFS.length})
          </button>
          {areas.map((a) => (
            <button
              key={a}
              type="button"
              className={`filter-btn ${refArea === a ? 'active' : ''}`}
              onClick={() => setRefArea(a)}
            >
              {a}
            </button>
          ))}
        </div>
        <div className="table-wrap">
          <table>
            <thead>
              <tr>
                <th>#</th>
                <th>Citation</th>
                <th>Engineering Application in Waml</th>
                <th>Source</th>
              </tr>
            </thead>
            <tbody>
              {filteredRefs.map((r) => (
                <tr key={r.id}>
                  <td><code>[{r.id}]</code></td>
                  <td>
                    <strong>{r.authors}</strong> ({r.year}). <em>{r.title}</em>. {r.venue}.
                  </td>
                  <td>{r.usage}</td>
                  <td><code>{r.sourceFile}</code></td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      </section>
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
        <h2>Platform and DLL compatibility</h2>
        <ul>
          <li><strong>Target OS:</strong> Windows x86-64 (Windows 10 / 11 for Per-Monitor DPI v2, <code>winsqlite3.dll</code>, and Windows 11 Dark Mode).</li>
          <li><strong>Build toolchain:</strong> FASM for Windows (only to assemble <code>waml.exe</code>); zero runtime dependencies for compiled apps.</li>
          <li><strong>Dynamic DLL loading:</strong> <code>winsqlite3.dll</code>, <code>winhttp.dll</code>, <code>gdiplus.dll</code>, <code>dwmapi.dll</code>, and <code>uxtheme.dll</code> load only if invoked.</li>
        </ul>
      </section>

      <section id="verification" className="doc-block">
        <h2>Automated verification suite (build.ps1)</h2>
        <p>Verified locally and in GitHub Actions (<code>.github/workflows/ci-windows.yml</code>):</p>
        <ul>
          <li>39/39 pure FASM x86-64 assembly unit tests (<code>tests/unit_lifecycle_test.asm</code>)</li>
          <li>35/35 example programs compiled under <code>--Werror</code> (<code>25,088–47,616 bytes</code>)</li>
          <li>13 CLI language, stdlib, SQLite3, TLS arena, hash-map, and optimizer suites</li>
          <li>8 Win32 GUI, daemon, modal <code>&lt;dialog&gt;</code>, reactive <code>state</code>, embedded asset, Dark Mode, and &gt;10 KB UTF-8 <code>&lt;textarea&gt;</code> E2E suites</li>
          <li>9/9 live loopback WinHTTP HTTPS/HTTP E2E checks + live ASLR-safe VEH crash trace check</li>
          <li>11 negative compiler, CLI flag, JSON metadata, and optimizer regression checks + 6/6 <code>vscode-waml</code> tests</li>
        </ul>
      </section>
    </>
  );
}
