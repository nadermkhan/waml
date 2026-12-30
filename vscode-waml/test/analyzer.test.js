const assert = require('assert');
const cp = require('child_process');
const fs = require('fs');
const path = require('path');

const { parseWamlDiagnostics, parseWamlJsonReport, mergeCompilerIndex, indexWamlDocument, isInScriptContext } = require('../out/wamlAnalyzer');
const catalog = require('../out/wamlCatalog');

let passed = 0;
function test(name, fn) {
  fn();
  passed++;
  console.log(`  [PASS] ${name}`);
}

console.log('=== Waml VS Code Extension Unit & Live Compiler Tests ===');

// 1. Validate JSON grammar, snippets, language-configuration, and package.json
test('JSON manifests & TextMate grammar parse cleanly with valid regexes', () => {
  const pkg = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'package.json'), 'utf8'));
  const langCfg = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'language-configuration.json'), 'utf8'));
  const grammar = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'syntaxes', 'waml.tmLanguage.json'), 'utf8'));
  const snippets = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'snippets', 'waml.code-snippets'), 'utf8'));

  assert.strictEqual(pkg.contributes.languages[0].id, 'waml');
  assert.ok(langCfg.brackets.length >= 4);
  assert.strictEqual(grammar.scopeName, 'source.waml');
  assert.ok(Object.keys(snippets).length >= 8);

  // Validate every regex pattern in grammar compiles in JS RegExp
  const checkPatterns = (obj) => {
    if (!obj || typeof obj !== 'object') return;
    for (const k of ['match', 'begin', 'end']) {
      if (typeof obj[k] === 'string') new RegExp(obj[k]);
    }
    for (const v of Object.values(obj)) {
      if (Array.isArray(v)) v.forEach(checkPatterns);
      else if (v && typeof v === 'object') checkPatterns(v);
    }
  };
  checkPatterns(grammar);
});

// 2. Catalog coverage checks
test('Catalog covers all v3.0 modules (env, fs, clipboard, process, db, http, json, task, arena, Math)', () => {
  for (const mod of ['env', 'fs', 'clipboard', 'process', 'db', 'http', 'json', 'task', 'arena', 'mem', 'ffi', 'uac', 'daemon', 'event', 'Math']) {
    assert.ok(Array.isArray(catalog.WAML_MODULES[mod]) && catalog.WAML_MODULES[mod].length > 0, `missing module ${mod}`);
  }
  assert.ok(catalog.WAML_TAGS.some((t) => t.name === 'canvas'));
  assert.ok(catalog.WAML_TAGS.some((t) => t.name === 'img'));
  assert.ok(catalog.WAML_TAGS.some((t) => t.name === 'contextmenu'));
  assert.ok(catalog.WAML_ATTRS.some((a) => a.name === 'theme'));
});

// 3. Document indexer: controls, structs, typed vars, functions, imports
test('Document indexer extracts controls, structs, fields, functions, typed vars & imports', () => {
  const sample = [
    '<window title="Test" theme="dark">',
    '  <canvas id="cv" w=200 h=150 />',
    '  <img id="pic" src="a.png" />',
    '  <button id="goBtn" onclick="run()">Go</button>',
    '</window>',
    '<script>',
    'import "math_mod.waml" as math;',
    'struct Task {',
    '  title: string;',
    '  score: float;',
    '}',
    'function run(): int {',
    '  let t: Task = new Task("Ship", 9.5);',
    '  return 0;',
    '}',
    '</script>'
  ].join('\n');

  const idx = indexWamlDocument(sample);
  assert.deepStrictEqual(idx.controls.map((c) => `${c.tag}#${c.id}`), ['canvas#cv', 'img#pic', 'button#goBtn']);
  assert.strictEqual(idx.structs.length, 1);
  assert.strictEqual(idx.structs[0].name, 'Task');
  assert.deepStrictEqual(idx.structs[0].fields.map((f) => `${f.name}:${f.type}`), ['title:string', 'score:float']);
  assert.strictEqual(idx.functions.length, 1);
  assert.strictEqual(idx.functions[0].name, 'run');
  assert.strictEqual(idx.variables.find((v) => v.name === 't').type, 'Task');
  assert.strictEqual(idx.imports[0].path, 'math_mod.waml');
  assert.strictEqual(idx.imports[0].alias, 'math');

  assert.strictEqual(isInScriptContext(sample, sample.indexOf('<canvas')), false);
  assert.strictEqual(isInScriptContext(sample, sample.indexOf('let t: Task')), true);
  assert.strictEqual(isInScriptContext('let x: int = 1;\n', 5), true);
});

// 4. Live integration test against real waml.exe --no-color --check
test('Diagnostic parser accurately parses live waml.exe errors, warnings, spans & Levenshtein hints', () => {
  const wamlExe = path.resolve(__dirname, '..', '..', 'waml.exe');
  assert.ok(fs.existsSync(wamlExe), `waml.exe must exist at ${wamlExe}`);

  const tmpFile = path.join(__dirname, '_live_diag_test.waml');
  const badSrc = [
    '<window title="Diag">',
    '  <label id="status" shield>Ok</label>',
    '  <button id="btn" x=10 y=10 w=80 h=30>Hi</button>',
    '</window>',
    '<script>',
    'struct Pt { score: float; }',
    'let p: Pt = new Pt(1.0);',
    'let bad: int = "wrong";',
    'statuz.text = "typo";',
    'console.log(String(p.z));',
    'console.log(String(p.scor));',
    'status.fillRect(0, 0, 10, 10, 0);',
    '</script>'
  ].join('\n');

  fs.writeFileSync(tmpFile, badSrc, 'utf8');
  let out = '';
  try {
    cp.execFileSync(wamlExe, ['--no-color', '--check', tmpFile], { encoding: 'utf8', stdio: ['ignore', 'pipe', 'pipe'] });
  } catch (err) {
    out = `${err.stdout || ''}\n${err.stderr || ''}`;
  } finally {
    fs.unlinkSync(tmpFile);
  }

  const diags = parseWamlDiagnostics(out);
  const e207 = diags.find((d) => d.code === 'E0207');
  const e312 = diags.find((d) => d.code === 'E0312');
  const e301 = diags.find((d) => d.code === 'E0301');
  const e305z = diags.find((d) => d.code === 'E0305' && d.line === 10);
  const e305s = diags.find((d) => d.code === 'E0305' && d.line === 11);
  const e306 = diags.find((d) => d.code === 'E0306');
  const w106 = diags.find((d) => d.code === 'W0106');

  assert.ok(e207 && e207.line === 2 && e207.spanLen === 6, 'E0207 unsupported attribute shield on <label>');
  assert.ok(e312 && e312.severity === 'error' && e312.line === 8 && e312.col === 5 && e312.spanLen === 3, 'E0312 exact location');
  assert.ok(e301 && e301.line === 9 && e301.suggestion === 'status', 'E0301 captures Levenshtein Quick Fix suggestion "status"');
  assert.ok(e305z && !e305z.suggestion, 'E0305 on 1-char p.z emits no bogus suggestion');
  assert.ok(e305s && e305s.suggestion === 'score', 'E0305 on p.scor suggests exact struct field "score"');
  assert.ok(e306 && e306.line === 12, 'E0306 unsupported canvas method on <label>');
  assert.ok(w106 && w106.severity === 'warning' && w106.line === 3, 'W0106 button without onclick');
});

// 5. Live integration test on clean example (zero diagnostics)
test('Clean example (examples/float_struct_test.waml) produces zero diagnostics', () => {
  const wamlExe = path.resolve(__dirname, '..', '..', 'waml.exe');
  const cleanFile = path.resolve(__dirname, '..', '..', 'examples', 'float_struct_test.waml');
  const out = cp.execFileSync(wamlExe, ['--no-color', '--check', '--Werror', cleanFile], { encoding: 'utf8' });
  const diags = parseWamlDiagnostics(out);
  assert.strictEqual(diags.length, 0);
});

// 6. Compiler-backed --check --json semantic metadata & capability-filtered completion
test('Compiler-backed --check --json feeds exact diagnostics, inferred Task[] types, and capability masks', () => {
  const wamlExe = path.resolve(__dirname, '..', '..', 'waml.exe');
  const langFile = path.resolve(__dirname, '..', '..', 'examples', 'tier1_lang_test.waml');
  const raw = cp.execFileSync(wamlExe, ['--no-color', '--check', '--json', langFile], { encoding: 'utf8' });
  const parsed = parseWamlJsonReport(raw);
  assert.ok(parsed && parsed.report.ok === true && parsed.diagnostics.length === 0);
  assert.strictEqual(parsed.report.structs[0].name, 'Task');

  // Verify mergeCompilerIndex resolves inferred `item` (from `for (let item of batch)`) to `Task`!
  const merged = mergeCompilerIndex(indexWamlDocument(fs.readFileSync(langFile, 'utf8')), parsed.report);
  assert.strictEqual(merged.variables.find((v) => v.name === 'item').type, 'Task');
  assert.strictEqual(merged.variables.find((v) => v.name === 'batch').type, 'Task[]');

  // Verify per-control capability attribute filtering matches compiler schema
  const lblAttrs = catalog.filterAttrsForTag('label').map((a) => a.name);
  assert.ok(!lblAttrs.includes('placeholder') && !lblAttrs.includes('shield') && !lblAttrs.includes('readonly') && !lblAttrs.includes('disabled'));
  const inAttrs = catalog.filterAttrsForTag('input').map((a) => a.name);
  assert.ok(inAttrs.includes('placeholder') && inAttrs.includes('readonly') && inAttrs.includes('disabled') && !inAttrs.includes('shield'));
});

console.log(`--- VS Code Extension Test Summary: ${passed} passed, 0 failed ---`);
