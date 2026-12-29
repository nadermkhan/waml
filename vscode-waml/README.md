# Waml for Visual Studio Code

Official VS Code language extension for [Waml v3.0](https://github.com/nadermkhan/waml) — the HTML & JS-like programming language compiled in pure FASM x86-64 assembly to standalone native Windows PE64 executables.

## Features

- **Syntax Highlighting**: Full TextMate grammar for Waml HTML UI markup (all 26 Win32 controls, `<window theme="dark">`, `<contextmenu>`, `<img>`, `<canvas>`, `<daemon>`, `<service>`), inline event handlers, and embedded `<script>` blocks (SSE2 `float`, `T[]`, `T?`, `struct`, `new`, `extern`, and built-in modules).
- **Live Compiler Diagnostics**: Runs `waml.exe --no-color --check` on save and while typing (debounced), showing exact error/warning squiggles (`E0101`–`E0402`, `W0101`–`W0110`) with caret-accurate spans and inline hints.
- **One-Click Quick Fixes**: Turns Waml's x86-64 Levenshtein `did you mean '...'?` hints directly into VS Code Quick Fix lightbulbs.
- **Context-Aware IntelliSense**: Autocomplete for tags, attributes, built-in modules (`env.*`, `fs.*`, `clipboard.*`, `process.*`, `db.*`, `http.*`, `json.*`, `task.*`, `arena.*`, `mem.*`, `ffi.*`, `uac.*`, `daemon.*`, `event.*`, `Math.*`), document HTML controls (including `<canvas>` 2D drawing methods and `<img>` `.src`), typed variables, and `struct` fields.
- **Hover Docs & Go-to-Definition**: Hover documentation for tags, attributes, APIs, and local symbols; Ctrl+Click jumps from `<script>` to HTML control `id`s, `struct`s, `function`s, and `import`ed `.waml` files.
- **Build & Run Commands**:
  - `Ctrl+Shift+B` — **Waml: Compile to Native PE64 (.exe)**
  - `F5` (or Editor Title Play button) — **Waml: Build and Run**
  - **Waml: Check File (`--check`)**
  - **Waml: Inspect AST & PE64 Map (`--debug`)**
- **Snippets**: `waml-win`, `waml-dark`, `waml-cli`, `waml-daemon`, `waml-struct`, `waml-db`, `waml-task`, `waml-extern`.

## Development & Installation

```powershell
cd vscode-waml
npm install
npm test          # Compiles TypeScript & runs analyzer/live waml.exe tests
npm run package   # Builds waml-lang-3.0.0.vsix
code --install-extension waml-lang-3.0.0.vsix
```

## Settings

| Setting | Default | Description |
|---|---|---|
| `waml.compilerPath` | `""` | Explicit path to `waml.exe` (auto-detects workspace root, parent folders, or `PATH`). |
| `waml.checkOnSave` | `true` | Run `waml.exe --no-color --check` on save. |
| `waml.checkOnType` | `true` | Run debounced diagnostics while typing. |
| `waml.checkDebounceMs` | `450` | Debounce delay in milliseconds. |
| `waml.warningsAsErrors` | `false` | Pass `--Werror` during Compile / Build & Run. |
| `waml.outputDir` | `"build"` | Output folder for compiled `.exe` binaries. |
