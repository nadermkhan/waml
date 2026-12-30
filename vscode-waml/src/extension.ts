import * as vscode from 'vscode';
import * as cp from 'child_process';
import * as fs from 'fs';
import * as os from 'os';
import * as path from 'path';
import {
  WAML_TAGS,
  WAML_ATTRS,
  WAML_MODULES,
  WAML_BUILTINS,
  WAML_TYPES,
  CANVAS_METHODS,
  CTRL_COMMON_MEMBERS,
  STRING_METHODS,
  ARRAY_METHODS,
  MAP_METHODS,
  filterAttrsForTag,
  DocEntry
} from './wamlCatalog';
import {
  parseWamlDiagnostics,
  parseWamlJsonReport,
  mergeCompilerIndex,
  indexWamlDocument,
  isInScriptContext,
  CompilerJsonReport,
  ParsedDiagnostic
} from './wamlAnalyzer';

let diagnosticCollection: vscode.DiagnosticCollection;
let outputChannel: vscode.OutputChannel;
let statusBarItem: vscode.StatusBarItem;
const debounceTimers = new Map<string, NodeJS.Timeout>();
const suggestionMap = new Map<string, ParsedDiagnostic[]>();
const compilerReportMap = new Map<string, CompilerJsonReport>();

export function activate(context: vscode.ExtensionContext): void {
  diagnosticCollection = vscode.languages.createDiagnosticCollection('waml');
  outputChannel = vscode.window.createOutputChannel('Waml Compiler');
  statusBarItem = vscode.window.createStatusBarItem(vscode.StatusBarAlignment.Left, 100);
  statusBarItem.command = 'waml.buildAndRun';
  statusBarItem.tooltip = 'Build and Run current .waml file (F5)';

  context.subscriptions.push(diagnosticCollection, outputChannel, statusBarItem);

  const selector: vscode.DocumentSelector = { language: 'waml' };

  // 1. Commands: Compile, Build & Run, Check, Debug Dump
  context.subscriptions.push(
    vscode.commands.registerCommand('waml.compile', () => runBuildCommand(false)),
    vscode.commands.registerCommand('waml.buildAndRun', () => runBuildCommand(true)),
    vscode.commands.registerCommand('waml.check', () => {
      const doc = vscode.window.activeTextEditor?.document;
      if (doc && doc.languageId === 'waml') {
        void checkDocument(doc, false);
      }
    }),
    vscode.commands.registerCommand('waml.debugDump', () => runDebugDump())
  );

  // 2. Live diagnostics on open, save, and debounced edit
  context.subscriptions.push(
    vscode.workspace.onDidOpenTextDocument((doc) => {
      if (doc.languageId === 'waml') void checkDocument(doc, false);
    }),
    vscode.workspace.onDidSaveTextDocument((doc) => {
      if (doc.languageId !== 'waml') return;
      const cfg = vscode.workspace.getConfiguration('waml');
      if (cfg.get<boolean>('checkOnSave', true)) {
        void checkDocument(doc, false);
      }
    }),
    vscode.workspace.onDidChangeTextDocument((ev) => {
      if (ev.document.languageId !== 'waml') return;
      const cfg = vscode.workspace.getConfiguration('waml');
      if (!cfg.get<boolean>('checkOnType', true)) return;
      const key = ev.document.uri.toString();
      const prev = debounceTimers.get(key);
      if (prev) clearTimeout(prev);
      const delay = cfg.get<number>('checkDebounceMs', 450);
      debounceTimers.set(
        key,
        setTimeout(() => {
          debounceTimers.delete(key);
          void checkDocument(ev.document, true);
        }, delay)
      );
    }),
    vscode.workspace.onDidCloseTextDocument((doc) => {
      diagnosticCollection.delete(doc.uri);
      suggestionMap.delete(doc.uri.toString());
      compilerReportMap.delete(doc.uri.toString());
    }),
    vscode.window.onDidChangeActiveTextEditor((ed) => updateStatusBar(ed))
  );

  // 3. Context-aware Completion Provider (HTML tags, attrs, modules, controls, structs, methods)
  context.subscriptions.push(
    vscode.languages.registerCompletionItemProvider(
      selector,
      {
        provideCompletionItems(doc, pos) {
          return provideWamlCompletions(doc, pos);
        }
      },
      '<',
      '.',
      ':',
      ' '
    )
  );

  // 4. Hover Provider
  context.subscriptions.push(
    vscode.languages.registerHoverProvider(selector, {
      provideHover(doc, pos) {
        return provideWamlHover(doc, pos);
      }
    })
  );

  // 5. Go-to-Definition Provider (controls, structs, functions, imports)
  context.subscriptions.push(
    vscode.languages.registerDefinitionProvider(selector, {
      provideDefinition(doc, pos) {
        return provideWamlDefinition(doc, pos);
      }
    })
  );

  // 6. Quick-Fix Code Actions (powered by Waml's x86-64 Levenshtein "did you mean '...'?")
  context.subscriptions.push(
    vscode.languages.registerCodeActionsProvider(
      selector,
      {
        provideCodeActions(doc, _range, ctx) {
          const parsed = suggestionMap.get(doc.uri.toString()) || [];
          const actions: vscode.CodeAction[] = [];
          for (const diag of ctx.diagnostics) {
            if (diag.source !== 'waml') continue;
            const match = parsed.find(
              (p) =>
                p.suggestion &&
                p.code === String(diag.code) &&
                p.line - 1 === diag.range.start.line &&
                p.col - 1 === diag.range.start.character
            );
            if (!match || !match.suggestion) continue;
            const fix = new vscode.CodeAction(
              `Replace with '${match.suggestion}'`,
              vscode.CodeActionKind.QuickFix
            );
            fix.edit = new vscode.WorkspaceEdit();
            fix.edit.replace(doc.uri, diag.range, match.suggestion);
            fix.diagnostics = [diag];
            fix.isPreferred = true;
            actions.push(fix);
          }
          return actions;
        }
      },
      { providedCodeActionKinds: [vscode.CodeActionKind.QuickFix] }
    )
  );

  // Initial check & status bar for already-open editor
  updateStatusBar(vscode.window.activeTextEditor);
  for (const doc of vscode.workspace.textDocuments) {
    if (doc.languageId === 'waml') void checkDocument(doc, false);
  }
}

export function deactivate(): void {
  for (const t of debounceTimers.values()) clearTimeout(t);
  debounceTimers.clear();
}

function updateStatusBar(editor: vscode.TextEditor | undefined): void {
  if (editor && editor.document.languageId === 'waml') {
    statusBarItem.text = '$(play) Waml Build & Run';
    statusBarItem.show();
  } else {
    statusBarItem.hide();
  }
}

function resolveCompilerPath(doc?: vscode.TextDocument): string | null {
  const cfgPath = vscode.workspace.getConfiguration('waml').get<string>('compilerPath', '').trim();
  if (cfgPath && fs.existsSync(cfgPath)) return cfgPath;

  // Check workspace folders
  if (vscode.workspace.workspaceFolders) {
    for (const folder of vscode.workspace.workspaceFolders) {
      const cand = path.join(folder.uri.fsPath, 'waml.exe');
      if (fs.existsSync(cand)) return cand;
    }
  }

  // Walk upward from current file (handles opening examples/hello.waml directly)
  if (doc && !doc.isUntitled) {
    let dir = path.dirname(doc.uri.fsPath);
    for (let depth = 0; depth < 4; depth++) {
      const cand = path.join(dir, 'waml.exe');
      if (fs.existsSync(cand)) return cand;
      const parent = path.dirname(dir);
      if (parent === dir) break;
      dir = parent;
    }
  }

  // Fallback to PATH
  return 'waml.exe';
}

async function checkDocument(doc: vscode.TextDocument, useTempFile: boolean): Promise<void> {
  const compiler = resolveCompilerPath(doc);
  if (!compiler) return;

  let targetPath = doc.uri.fsPath;
  let tempPath: string | null = null;
  let cwd = doc.isUntitled ? os.tmpdir() : path.dirname(doc.uri.fsPath);

  if (useTempFile || doc.isDirty || doc.isUntitled) {
    // Write temp file in same directory when possible so relative `import "..."` resolves cleanly!
    const baseDir = doc.isUntitled ? os.tmpdir() : path.dirname(doc.uri.fsPath);
    const tmpName = `._waml_vscode_chk_${process.pid}.waml`;
    tempPath = path.join(baseDir, tmpName);
    try {
      fs.writeFileSync(tempPath, doc.getText(), 'utf8');
      targetPath = tempPath;
      cwd = baseDir;
    } catch {
      return;
    }
  }

  const args = ['--no-color', '--check', '--json', targetPath];
  await new Promise<void>((resolve) => {
    cp.execFile(compiler, args, { cwd, windowsHide: true, timeout: 8000 }, (_err, stdout, stderr) => {
      if (tempPath) {
        try { fs.unlinkSync(tempPath); } catch { /* ignore */ }
      }
      const combined = `${stdout || ''}\n${stderr || ''}`;
      const jsonParsed = parseWamlJsonReport(stdout || '');
      let parsed: ParsedDiagnostic[];
      if (jsonParsed) {
        parsed = jsonParsed.diagnostics;
        compilerReportMap.set(doc.uri.toString(), jsonParsed.report);
      } else {
        parsed = parseWamlDiagnostics(combined);
      }

      const diags: vscode.Diagnostic[] = [];
      const docParsed: ParsedDiagnostic[] = [];
      const targetBase = path.basename(targetPath).toLowerCase();

      for (const d of parsed) {
        // Keep diagnostics belonging to this file (ignore secondary module diagnostics if different file)
        if (d.file && path.basename(d.file).toLowerCase() !== targetBase) {
          continue;
        }
        const lineIdx = Math.min(Math.max(0, d.line - 1), Math.max(0, doc.lineCount - 1));
        const colIdx = Math.max(0, d.col - 1);
        const range = new vscode.Range(lineIdx, colIdx, lineIdx, colIdx + d.spanLen);
        let msg = d.message;
        if (d.helps.length > 0) msg += `\nHint: ${d.helps.join(' ')}`;
        const sev = d.severity === 'error' ? vscode.DiagnosticSeverity.Error : vscode.DiagnosticSeverity.Warning;
        const vd = new vscode.Diagnostic(range, msg, sev);
        vd.code = d.code;
        vd.source = 'waml';
        diags.push(vd);
        docParsed.push(d);
      }

      diagnosticCollection.set(doc.uri, diags);
      suggestionMap.set(doc.uri.toString(), docParsed);
      resolve();
    });
  });
}

async function runBuildCommand(andRun: boolean): Promise<void> {
  const editor = vscode.window.activeTextEditor;
  if (!editor || editor.document.languageId !== 'waml') {
    vscode.window.showWarningMessage('Open a .waml file to compile.');
    return;
  }
  if (editor.document.isDirty) {
    await editor.document.save();
  }

  const doc = editor.document;
  const compiler = resolveCompilerPath(doc);
  if (!compiler) {
    vscode.window.showErrorMessage('Could not locate waml.exe. Set waml.compilerPath in VS Code settings.');
    return;
  }

  const cfg = vscode.workspace.getConfiguration('waml');
  const werror = cfg.get<boolean>('warningsAsErrors', false);
  const outDirRel = cfg.get<string>('outputDir', 'build').trim() || 'build';
  const wsRoot = vscode.workspace.getWorkspaceFolder(doc.uri)?.uri.fsPath || path.dirname(doc.uri.fsPath);
  const outDir = path.isAbsolute(outDirRel) ? outDirRel : path.join(wsRoot, outDirRel);
  fs.mkdirSync(outDir, { recursive: true });

  const baseName = path.basename(doc.uri.fsPath, path.extname(doc.uri.fsPath));
  const outExe = path.join(outDir, `${baseName}.exe`);

  const args = ['--no-color'];
  if (werror) args.push('--Werror');
  args.push(doc.uri.fsPath, '-o', outExe);

  outputChannel.clear();
  outputChannel.show(true);
  outputChannel.appendLine(`> ${compiler} ${args.join(' ')}`);

  cp.execFile(compiler, args, { cwd: wsRoot, windowsHide: true }, (err, stdout, stderr) => {
    const combined = `${stdout || ''}${stderr || ''}`;
    if (combined.trim()) outputChannel.appendLine(combined.trim());

    void checkDocument(doc, false);

    if (err) {
      vscode.window.showErrorMessage(`Waml compilation failed for ${baseName}.waml (see Output: Waml Compiler).`);
      return;
    }

    if (!andRun) {
      vscode.window.showInformationMessage(`Compiled native PE64: ${path.relative(wsRoot, outExe)}`);
      return;
    }

    let term = vscode.window.terminals.find((t) => t.name === 'Waml Run');
    if (!term) term = vscode.window.createTerminal({ name: 'Waml Run', cwd: wsRoot });
    term.show(true);
    term.sendText(`& "${outExe}"`);
  });
}

async function runDebugDump(): Promise<void> {
  const editor = vscode.window.activeTextEditor;
  if (!editor || editor.document.languageId !== 'waml') return;
  if (editor.document.isDirty) await editor.document.save();
  const compiler = resolveCompilerPath(editor.document);
  if (!compiler) return;

  outputChannel.clear();
  outputChannel.show(true);
  cp.execFile(
    compiler,
    ['--no-color', '--check', '--debug', editor.document.uri.fsPath],
    { cwd: path.dirname(editor.document.uri.fsPath), windowsHide: true },
    (_err, stdout, stderr) => {
      outputChannel.appendLine(`${stdout || ''}${stderr || ''}`);
    }
  );
}

function toCompletionItem(e: DocEntry, kind: vscode.CompletionItemKind): vscode.CompletionItem {
  const item = new vscode.CompletionItem(e.name, kind);
  item.detail = e.detail;
  item.documentation = new vscode.MarkdownString(e.doc);
  if (e.snippet) item.insertText = new vscode.SnippetString(e.snippet);
  return item;
}

function provideWamlCompletions(doc: vscode.TextDocument, pos: vscode.Position): vscode.CompletionItem[] {
  const text = doc.getText();
  const offset = doc.offsetAt(pos);
  const linePrefix = doc.lineAt(pos.line).text.slice(0, pos.character);
  const report = compilerReportMap.get(doc.uri.toString());
  const idx = mergeCompilerIndex(indexWamlDocument(text), report);

  if (!isInScriptContext(text, offset)) {
    // Tag completion right after `<`
    if (/<[A-Za-z0-9_-]*$/.test(linePrefix)) {
      return WAML_TAGS.map((t) => toCompletionItem(t, vscode.CompletionItemKind.Class));
    }
    // Per-control capability-filtered attribute completion inside open tag
    const openTagMatch = /<([A-Za-z][A-Za-z0-9_-]*)\s+[^>]*$/.exec(linePrefix);
    if (openTagMatch) {
      const tagName = openTagMatch[1].toLowerCase();
      const ctrlCaps = report?.controls.find((c) => c.line === pos.line + 1)?.caps;
      return filterAttrsForTag(tagName, ctrlCaps).map((a) => toCompletionItem(a, vscode.CompletionItemKind.Property));
    }
    return [];
  }

  // Inside <script> / JS:
  // 1. Member access after `ident.`
  const dotMatch = /([A-Za-z_][A-Za-z0-9_]*)\.[A-Za-z0-9_]*$/.exec(linePrefix);
  if (dotMatch) {
    const recv = dotMatch[1];

    // Imported module namespace (`import "mod.waml" as ns;` -> `ns.fn()`)
    const nsFns = idx.functions.filter((f) => f.ns === recv);
    if (nsFns.length > 0) {
      return nsFns.map((f) =>
        toCompletionItem({ name: f.name, detail: `${recv}.${f.name}(${f.params}): ${f.retType}`, doc: `Imported function from module namespace \`${recv}\`.` }, vscode.CompletionItemKind.Function)
      );
    }

    // Built-in module (db., http., json., fs., env., clipboard., process., task., arena., Math., ...)
    if (WAML_MODULES[recv]) {
      return WAML_MODULES[recv].map((m) => toCompletionItem(m, vscode.CompletionItemKind.Method));
    }

    // HTML control by id
    const ctrl = idx.controls.find((c) => c.id === recv);
    if (ctrl) {
      if (ctrl.tag === 'canvas') {
        return [
          ...CANVAS_METHODS.map((m) => toCompletionItem(m, vscode.CompletionItemKind.Method)),
          ...CTRL_COMMON_MEMBERS.map((m) => toCompletionItem(m, vscode.CompletionItemKind.Property))
        ];
      }
      if (ctrl.tag === 'img' || ctrl.tag === 'image') {
        return [
          toCompletionItem({ name: 'src', detail: 'img.src = path', doc: 'Dynamically loads PNG/JPG/BMP into `<img>` via `gdiplus.dll`.' }, vscode.CompletionItemKind.Property),
          ...CTRL_COMMON_MEMBERS.map((m) => toCompletionItem(m, vscode.CompletionItemKind.Property))
        ];
      }
      return CTRL_COMMON_MEMBERS.map((m) => toCompletionItem(m, vscode.CompletionItemKind.Property));
    }

    // Typed variable (struct fields, string methods, array/T[] methods, map methods)
    const v = idx.variables.find((x) => x.name === recv);
    if (v) {
      const baseType = v.type.replace(/\?$/, '');
      const st = idx.structs.find((s) => s.name === baseType);
      if (st) {
        return st.fields.map((f) =>
          toCompletionItem({ name: f.name, detail: `${st.name}.${f.name}: ${f.type}`, doc: `Compile-time field on struct \`${st.name}\`.` }, vscode.CompletionItemKind.Field)
        );
      }
      if (baseType === 'string' || baseType === 'str') {
        return STRING_METHODS.map((m) => toCompletionItem(m, vscode.CompletionItemKind.Method));
      }
      if (baseType === 'array' || baseType === 'arr' || baseType.endsWith('[]')) {
        return ARRAY_METHODS.map((m) => toCompletionItem(m, vscode.CompletionItemKind.Method));
      }
      if (baseType === 'map' || baseType === 'dict') {
        return MAP_METHODS.map((m) => toCompletionItem(m, vscode.CompletionItemKind.Method));
      }
    }

    // Fallback: common string/array/map methods
    return [
      ...STRING_METHODS.map((m) => toCompletionItem(m, vscode.CompletionItemKind.Method)),
      ...ARRAY_METHODS.map((m) => toCompletionItem(m, vscode.CompletionItemKind.Method)),
      ...MAP_METHODS.map((m) => toCompletionItem(m, vscode.CompletionItemKind.Method))
    ];
  }

  // 2. Type annotation after `:`
  if (/:\s*[A-Za-z0-9_]*$/.test(linePrefix)) {
    return [
      ...WAML_TYPES.map((t) => toCompletionItem(t, vscode.CompletionItemKind.TypeParameter)),
      ...idx.structs.map((s) =>
        toCompletionItem({ name: s.name, detail: `struct ${s.name}`, doc: `User struct with ${s.fields.length} field(s).` }, vscode.CompletionItemKind.Struct)
      )
    ];
  }

  // 3. General script completions: modules, builtins, document controls, structs, functions
  const items: vscode.CompletionItem[] = [];
  for (const modName of Object.keys(WAML_MODULES)) {
    items.push(new vscode.CompletionItem(modName, vscode.CompletionItemKind.Module));
  }
  for (const b of WAML_BUILTINS) {
    items.push(toCompletionItem(b, vscode.CompletionItemKind.Function));
  }
  for (const c of idx.controls) {
    items.push(
      toCompletionItem({ name: c.id, detail: `<${c.tag} id="${c.id}">`, doc: `Native Win32 \`<${c.tag}>\` control declared on line ${c.line + 1}.` }, vscode.CompletionItemKind.Variable)
    );
  }
  for (const s of idx.structs) {
    items.push(
      toCompletionItem({ name: s.name, detail: `struct ${s.name}`, doc: `Struct record (${s.fields.map((f) => `${f.name}: ${f.type}`).join(', ')}).` }, vscode.CompletionItemKind.Struct)
    );
  }
  for (const f of idx.functions) {
    items.push(
      toCompletionItem({ name: f.name, detail: `function ${f.name}(${f.params}): ${f.retType}`, doc: `User function declared on line ${f.line + 1}.` }, vscode.CompletionItemKind.Function)
    );
  }
  return items;
}

function provideWamlHover(doc: vscode.TextDocument, pos: vscode.Position): vscode.Hover | undefined {
  const range = doc.getWordRangeAtPosition(pos, /[A-Za-z_][A-Za-z0-9_]*(?:\[\])?/);
  if (!range) return undefined;
  const word = doc.getText(range);
  const line = doc.lineAt(pos.line).text;
  const idx = indexWamlDocument(doc.getText());

  // Check `module.member` hover
  const beforeDot = line.slice(0, range.start.character);
  const modMatch = /([A-Za-z_][A-Za-z0-9_]*)\.$/.exec(beforeDot);
  if (modMatch) {
    const recv = modMatch[1];
    const modEntries = WAML_MODULES[recv];
    if (modEntries) {
      const hit = modEntries.find((m) => m.name === word);
      if (hit) {
        return new vscode.Hover(new vscode.MarkdownString(`\`\`\`ts\n${hit.detail}\n\`\`\`\n${hit.doc}`), range);
      }
    }
    const ctrl = idx.controls.find((c) => c.id === recv);
    if (ctrl && ctrl.tag === 'canvas') {
      const cm = CANVAS_METHODS.find((m) => m.name === word);
      if (cm) return new vscode.Hover(new vscode.MarkdownString(`\`\`\`ts\n${cm.detail}\n\`\`\`\n${cm.doc}`), range);
    }
  }

  // Document controls, structs, functions
  const ctrl = idx.controls.find((c) => c.id === word);
  if (ctrl) {
    return new vscode.Hover(
      new vscode.MarkdownString(`**Waml Control** \`<${ctrl.tag} id="${ctrl.id}">\` (line ${ctrl.line + 1})`),
      range
    );
  }
  const st = idx.structs.find((s) => s.name === word);
  if (st) {
    const fieldsDoc = st.fields.map((f) => `  ${f.name}: ${f.type};`).join('\n');
    return new vscode.Hover(
      new vscode.MarkdownString(`\`\`\`ts\nstruct ${st.name} {\n${fieldsDoc}\n}\n\`\`\``),
      range
    );
  }
  const fn = idx.functions.find((f) => f.name === word);
  if (fn) {
    return new vscode.Hover(
      new vscode.MarkdownString(`\`\`\`ts\nfunction ${fn.name}(${fn.params}): ${fn.retType}\n\`\`\``),
      range
    );
  }

  // Catalog tags, attrs, builtins, types
  for (const list of [WAML_TAGS, WAML_ATTRS, WAML_BUILTINS, WAML_TYPES]) {
    const hit = list.find((e) => e.name === word);
    if (hit) {
      return new vscode.Hover(new vscode.MarkdownString(`**${hit.name}** — *${hit.detail}*\n\n${hit.doc}`), range);
    }
  }
  return undefined;
}

function provideWamlDefinition(doc: vscode.TextDocument, pos: vscode.Position): vscode.Location | undefined {
  const line = doc.lineAt(pos.line).text;
  const idx = indexWamlDocument(doc.getText());

  // 1. Ctrl+Click on import path opens the imported .waml file
  for (const imp of idx.imports) {
    if (imp.line === pos.line && pos.character >= imp.col && pos.character <= imp.col + imp.path.length) {
      const target = path.resolve(path.dirname(doc.uri.fsPath), imp.path);
      if (fs.existsSync(target)) {
        return new vscode.Location(vscode.Uri.file(target), new vscode.Position(0, 0));
      }
    }
  }

  const range = doc.getWordRangeAtPosition(pos, /[A-Za-z_][A-Za-z0-9_]*/);
  if (!range) return undefined;
  const word = doc.getText(range);

  // 2. HTML control `id`
  const ctrl = idx.controls.find((c) => c.id === word);
  if (ctrl) {
    return new vscode.Location(doc.uri, new vscode.Position(ctrl.line, ctrl.col));
  }

  // 3. Struct definition
  const st = idx.structs.find((s) => s.name === word);
  if (st) {
    return new vscode.Location(doc.uri, new vscode.Position(st.line, st.col));
  }

  // 4. Function definition
  const fn = idx.functions.find((f) => f.name === word);
  if (fn) {
    return new vscode.Location(doc.uri, new vscode.Position(fn.line, fn.col));
  }

  return undefined;
}
