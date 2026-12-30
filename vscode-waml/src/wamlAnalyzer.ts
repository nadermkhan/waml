export interface ParsedDiagnostic {
  severity: 'error' | 'warning';
  code: string;
  message: string;
  file: string;
  line: number;       // 1-based
  col: number;        // 1-based
  spanLen: number;
  label: string;
  notes: string[];
  helps: string[];
  suggestion?: string;
}

export interface ControlSymbol {
  id: string;
  tag: string;
  caps?: number;
  line: number;       // 0-based
  col: number;        // 0-based
}

export interface StructFieldSymbol {
  name: string;
  type: string;
  line: number;       // 0-based
}

export interface StructSymbol {
  name: string;
  fields: StructFieldSymbol[];
  line: number;       // 0-based
  col: number;        // 0-based
}

export interface FuncSymbol {
  name: string;
  ns?: string;
  params: string;
  retType: string;
  line: number;       // 0-based
  col: number;        // 0-based
}

export interface VarSymbol {
  name: string;
  type: string;
  line: number;       // 0-based
  col: number;        // 0-based
}

export interface ImportSymbol {
  path: string;
  alias?: string;
  line: number;       // 0-based
  col: number;        // 0-based
}

export interface CompilerJsonDiag {
  severity: 'error' | 'warning';
  code: string;
  message: string;
  subject: string;
  file: string;
  line: number;
  col: number;
  span: number;
  label: string;
  help: string;
  suggestion: string;
}

export interface CompilerJsonReport {
  ok: boolean;
  file: string;
  diagnostics: CompilerJsonDiag[];
  controls: Array<{ id: string; kind: number; tag: string; caps: number; line: number }>;
  structs: Array<{ name: string; line: number; fields: Array<{ name: string; type: string }> }>;
  functions: Array<{ name: string; ns: string; params: number; returnType: string; line: number }>;
  symbols: Array<{ name: string; type: string; elemType: string; structName: string; nullable: boolean; scope: number; line: number }>;
}

export interface DocumentIndex {
  controls: ControlSymbol[];
  structs: StructSymbol[];
  functions: FuncSymbol[];
  variables: VarSymbol[];
  imports: ImportSymbol[];
}

const RE_HEADER = /^(error|warning)\[([EW]\d{4})\]:\s+(.+)$/;
const RE_LOC = /^\s*-->\s+(.+):(\d+):(\d+)\s*$/;
const RE_CARET = /^\s*\|\s*(\^+)(?:\s+(.*))?$/;
const RE_META = /^\s*=\s+(note|help):\s+(.+)$/;
const RE_SUGG = /did you mean '([^']+)'\?/i;

/**
 * Parses Waml's Toulmin diagnostic output (`waml.exe --no-color --check`)
 * into structured diagnostics with exact 1-based line, column, caret span,
 * and optional Levenshtein typo suggestion.
 */
export function parseWamlDiagnostics(rawOutput: string): ParsedDiagnostic[] {
  const lines = rawOutput.replace(/\r\n/g, '\n').split('\n');
  const results: ParsedDiagnostic[] = [];
  let cur: ParsedDiagnostic | null = null;

  for (const line of lines) {
    const h = RE_HEADER.exec(line);
    if (h) {
      if (cur) results.push(cur);
      cur = {
        severity: h[1] as 'error' | 'warning',
        code: h[2],
        message: h[3].trim(),
        file: '',
        line: 1,
        col: 1,
        spanLen: 1,
        label: '',
        notes: [],
        helps: []
      };
      continue;
    }
    if (!cur) continue;

    const loc = RE_LOC.exec(line);
    if (loc) {
      cur.file = loc[1].trim();
      cur.line = Math.max(1, parseInt(loc[2], 10));
      cur.col = Math.max(1, parseInt(loc[3], 10));
      continue;
    }

    const caret = RE_CARET.exec(line);
    if (caret) {
      cur.spanLen = Math.max(1, caret[1].length);
      if (caret[2]) cur.label = caret[2].trim();
      continue;
    }

    const meta = RE_META.exec(line);
    if (meta) {
      const text = meta[2].trim();
      if (meta[1] === 'note') {
        cur.notes.push(text);
      } else {
        cur.helps.push(text);
        const s = RE_SUGG.exec(text);
        if (s) cur.suggestion = s[1];
      }
      continue;
    }

    if (/^error:\s+aborting\b/.test(line)) {
      if (cur) {
        results.push(cur);
        cur = null;
      }
    }
  }

  if (cur) results.push(cur);
  return results;
}

/**
 * Lightweight single-pass document indexer for HTML controls (`id="..."`),
 * `struct` records & fields, `function` / `extern` definitions, typed `let`/`const`/`var`
 * declarations, and `import` directives.
 */
export function indexWamlDocument(text: string): DocumentIndex {
  const controls: ControlSymbol[] = [];
  const structs: StructSymbol[] = [];
  const functions: FuncSymbol[] = [];
  const variables: VarSymbol[] = [];
  const imports: ImportSymbol[] = [];

  const lines = text.replace(/\r\n/g, '\n').split('\n');

  let curStruct: StructSymbol | null = null;

  for (let i = 0; i < lines.length; i++) {
    const line = lines[i];

    // Inside struct body
    if (curStruct) {
      if (line.includes('}')) {
        structs.push(curStruct);
        curStruct = null;
        continue;
      }
      const fm = /^\s*([A-Za-z_][A-Za-z0-9_]*)\s*:\s*([A-Za-z_][A-Za-z0-9_]*(?:\[\])?\??)/.exec(line);
      if (fm) {
        curStruct.fields.push({ name: fm[1], type: fm[2], line: i });
      }
      continue;
    }

    // HTML control tag with id="..."
    const tagRe = /<([A-Za-z][A-Za-z0-9_-]*)\b[^>]*\bid\s*=\s*["']([^"']+)["']/g;
    let tm: RegExpExecArray | null;
    while ((tm = tagRe.exec(line)) !== null) {
      const idIdx = line.indexOf(tm[2], tm.index);
      controls.push({
        tag: tm[1].toLowerCase(),
        id: tm[2],
        line: i,
        col: idIdx >= 0 ? idIdx : tm.index
      });
    }

    // HTML <import src="..." [as="..."] />
    const htmlImp = /<import\b[^>]*\bsrc\s*=\s*["']([^"']+)["'](?:[^>]*\bas\s*=\s*["']([^"']+)["'])?/i.exec(line);
    if (htmlImp) {
      imports.push({
        path: htmlImp[1],
        alias: htmlImp[2],
        line: i,
        col: line.indexOf(htmlImp[1])
      });
    }

    // JS import "file.waml" [as ns];
    const jsImp = /^\s*import\s+["']([^"']+)["'](?:\s+as\s+([A-Za-z_][A-Za-z0-9_]*))?/.exec(line);
    if (jsImp) {
      imports.push({
        path: jsImp[1],
        alias: jsImp[2],
        line: i,
        col: line.indexOf(jsImp[1])
      });
    }

    // struct Name { ... } (single-line or multi-line)
    const stStart = /^\s*struct\s+([A-Za-z_][A-Za-z0-9_]*)\s*\{(.*)$/.exec(line);
    if (stStart) {
      const st: StructSymbol = {
        name: stStart[1],
        fields: [],
        line: i,
        col: line.indexOf(stStart[1])
      };
      const rest = stStart[2];
      if (rest.includes('}')) {
        const inner = rest.slice(0, rest.indexOf('}'));
        const fRe = /([A-Za-z_][A-Za-z0-9_]*)\s*:\s*([A-Za-z_][A-Za-z0-9_]*(?:\[\])?\??)/g;
        let fm: RegExpExecArray | null;
        while ((fm = fRe.exec(inner)) !== null) {
          st.fields.push({ name: fm[1], type: fm[2], line: i });
        }
        structs.push(st);
      } else {
        curStruct = st;
      }
      continue;
    }

    // function / extern function definition
    const fnRe = /^\s*(?:extern\s+"[^"]+"\s+)?(?:function|fn)\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(([^)]*)\)(?:\s*:\s*([A-Za-z_][A-Za-z0-9_]*(?:\[\])?\??))?/.exec(line);
    if (fnRe) {
      functions.push({
        name: fnRe[1],
        params: fnRe[2].trim(),
        retType: fnRe[3] || 'void',
        line: i,
        col: line.indexOf(fnRe[1])
      });
      // Also index typed function parameters for dot-completions inside the function!
      if (fnRe[2].trim()) {
        for (const p of fnRe[2].split(',')) {
          const pm = /^\s*([A-Za-z_][A-Za-z0-9_]*)\s*:\s*([A-Za-z_][A-Za-z0-9_]*(?:\[\])?\??)/.exec(p);
          if (pm) {
            variables.push({ name: pm[1], type: pm[2], line: i, col: line.indexOf(pm[1]) });
          }
        }
      }
      continue;
    }

    // let/var/const declaration with explicit type or `new StructName(...)` inference
    const varTyped = /^\s*(?:let|var|const)\s+([A-Za-z_][A-Za-z0-9_]*)\s*:\s*([A-Za-z_][A-Za-z0-9_]*(?:\[\])?\??)/.exec(line);
    if (varTyped) {
      variables.push({
        name: varTyped[1],
        type: varTyped[2],
        line: i,
        col: line.indexOf(varTyped[1])
      });
      continue;
    }

    const varNew = /^\s*(?:let|var|const)\s+([A-Za-z_][A-Za-z0-9_]*)\s*=\s*new\s+([A-Za-z_][A-Za-z0-9_]*)\s*\(/.exec(line);
    if (varNew) {
      variables.push({
        name: varNew[1],
        type: varNew[2],
        line: i,
        col: line.indexOf(varNew[1])
      });
    }
  }

  return { controls, structs, functions, variables, imports };
}

/**
 * Determines whether the given line/character offset is inside `<script>...</script>`
 * or a pure-JS `.waml` file (no leading `<` UI markup).
 */
export function isInScriptContext(text: string, offset: number): boolean {
  const trimmed = text.replace(/^\uFEFF/, '').trimStart();
  if (!trimmed.startsWith('<')) return true;

  const before = text.slice(0, offset);
  const lastOpen = before.lastIndexOf('<script');
  if (lastOpen < 0) return false;
  const lastClose = before.lastIndexOf('</script');
  if (lastClose > lastOpen) return false;
  const openGt = before.indexOf('>', lastOpen);
  return openGt >= 0 && openGt < offset;
}

/**
 * Parses compiler-backed JSON output from `waml.exe --check --json` (Erdweg et al. SLE 2013).
 * Returns null if output is not valid Waml JSON (allowing fallback to text parser).
 */
export function parseWamlJsonReport(rawOutput: string): { report: CompilerJsonReport; diagnostics: ParsedDiagnostic[] } | null {
  const start = rawOutput.indexOf('{');
  const end = rawOutput.lastIndexOf('}');
  if (start < 0 || end <= start) return null;
  try {
    const obj = JSON.parse(rawOutput.slice(start, end + 1)) as CompilerJsonReport;
    if (!obj || !Array.isArray(obj.diagnostics)) return null;
    const diagnostics: ParsedDiagnostic[] = obj.diagnostics.map((d) => ({
      severity: d.severity === 'warning' ? 'warning' : 'error',
      code: d.code || '',
      message: d.subject ? `${d.message} '${d.subject}'` : d.message,
      file: d.file || '',
      line: Math.max(1, d.line || 1),
      col: Math.max(1, d.col || 1),
      spanLen: Math.max(1, d.span || 1),
      label: d.label || '',
      notes: [],
      helps: d.help ? [d.help] : [],
      suggestion: d.suggestion || undefined
    }));
    return { report: obj, diagnostics };
  } catch {
    return null;
  }
}

/**
 * Merges compiler-resolved semantic metadata (`--check --json`) into the local
 * document index so IntelliSense sees exact capability masks, inferred variable
 * types (including `Task[]` and `for..of` loop variables), and imported module functions.
 */
export function mergeCompilerIndex(localIdx: DocumentIndex, report?: CompilerJsonReport): DocumentIndex {
  if (!report) return localIdx;

  const controls = [...localIdx.controls];
  for (const cc of report.controls || []) {
    if (!cc.id) continue;
    const tag = cc.tag.replace(/^<|>$/g, '');
    const existing = controls.find((c) => c.id === cc.id);
    if (existing) {
      existing.tag = tag;
      existing.caps = cc.caps;
    } else {
      controls.push({ id: cc.id, tag, caps: cc.caps, line: Math.max(0, cc.line - 1), col: 0 });
    }
  }

  const structs = [...localIdx.structs];
  for (const cs of report.structs || []) {
    if (!structs.some((s) => s.name === cs.name)) {
      structs.push({
        name: cs.name,
        fields: (cs.fields || []).map((f) => ({ name: f.name, type: f.type, line: Math.max(0, cs.line - 1) })),
        line: Math.max(0, cs.line - 1),
        col: 0
      });
    }
  }

  const functions = [...localIdx.functions];
  for (const cf of report.functions || []) {
    const existing = functions.find((f) => f.name === cf.name && (f.ns || '') === (cf.ns || ''));
    if (!existing) {
      functions.push({
        name: cf.name,
        ns: cf.ns || undefined,
        params: cf.params > 0 ? `${cf.params} arg${cf.params === 1 ? '' : 's'}` : '',
        retType: cf.returnType || 'int',
        line: Math.max(0, cf.line - 1),
        col: 0
      });
    }
  }

  const variables = [...localIdx.variables];
  for (const sy of report.symbols || []) {
    let resolvedType = sy.type;
    if (sy.type === 'struct' && sy.structName) {
      resolvedType = sy.structName;
    } else if (sy.type === 'array' && sy.structName) {
      resolvedType = `${sy.structName}[]`;
    } else if (sy.type === 'array' && sy.elemType && sy.elemType !== 'any') {
      resolvedType = `${sy.elemType}[]`;
    }
    if (sy.nullable) resolvedType += '?';

    const existing = variables.find((v) => v.name === sy.name);
    if (existing) {
      existing.type = resolvedType;
    } else {
      variables.push({ name: sy.name, type: resolvedType, line: Math.max(0, sy.line - 1), col: 0 });
    }
  }

  return { controls, structs, functions, variables, imports: localIdx.imports };
}
