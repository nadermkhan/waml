# Waml

Waml is a small programming language for building native Windows apps. You describe the window in HTML-like markup, write the logic in a typed, JavaScript-like style, and compile it all to a single `.exe`.

The compiler is written in x86-64 assembly (FASM). The apps it builds are usually 25–48 KB and run without Electron, WebView2 or extra DLLs.

![Waml v3.0 Overview](manual/assets/waml-hero.png)

[Web docs](https://nadermkhan.github.io/waml/) · [Source and issues](https://github.com/nadermkhan/waml)

## Example

```html
<window title="Counter" width=380 height=180 theme="dark">
  <label>Progress: {{count}}%</label>
  <progress value={{count}} />
  <row>
    <button onclick="step()">+25%</button>
    <button onclick="reset()">Reset</button>
    <button onclick="close()">Quit</button>
  </row>
</window>

<script>
  state count: int = 25;

  function step() {
    if (count < 100) {
      count = count + 25;
    }
  }

  function reset() {
    count = 0;
  }
</script>
```

You don't have to position anything by hand, and the label and progress bar update when `count` changes.

## Getting started

You need Windows (x64) and [FASM](https://flatassembler.net/).

Build the compiler and run the tests:

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

If the script can't find FASM, point it there:

```powershell
.\build.ps1 -FasmPath C:\fasm\FASM.EXE
```

Then compile an app and run it:

```powershell
.\waml.exe examples\showcase.waml -o build\showcase.exe
.\build\showcase.exe
```

To check a file without building it:

```powershell
.\waml.exe --check --json examples\tier3_opt_test.waml
```

## What you get

- **Native UI:** 35 HTML-aligned Win32 controls (including `<h1>`–`<h3>`, multi-column `<table checkboxes>`, declarative `<tab>` panels, `<toolbar>`, `<richedit>`, `<scrollview>`, `<splitter>`, `<panel bg border>`, `<dropzone>`, `<toggle>`, `<select editable>`, `<listbox multiple>`, `<input type="time">`, multi-part `<statusbar>`, `<commandlink>`, `<splitbutton>`, `<radiogroup>`, `taskDialog`, `toast`), menus, dialogs, dark mode, a canvas and images.
- **A typed language:** structs, arrays, maps, null safety, `defer` and modules.
- **Batteries included (single binary, zero external headers):** JSON, HTTP, SQLite, files, clipboard, processes, threads, `crypto.*` (SHA-256/HMAC/CSPRNG/DPAPI), `reg.*`, `sys.*`, `time.*`, `path.*`, embedded `std.*` modules (`import { sha256 } from std.crypto;`, `import * as win from std.win32;`), and calls into any DLL.
- **More than windows:** console tools, background daemons and Windows services.
- **Helpful errors:** clear compiler messages, crash reports with line numbers, and a VS Code extension.

## Documentation

- [Language reference](manual/language.md)
- [Native controls reference (all 35 components)](manual/controls.md)
- [UI, layout, dialogs and graphics](manual/ui-and-graphics.md)
- [Standard library and system APIs](manual/stdlib-and-system.md)
- [Runtime, memory and crash traces](manual/runtime-and-memory.md)
- [CLI, diagnostics and VS Code](manual/diagnostics-and-ide.md)
- [Compiler architecture](manual/architecture.md)
- [Research behind the design](manual/research.md)

## Signing your app

Executables built with Waml can be signed with `signtool` from the Windows SDK:

```powershell
.\waml.exe app.waml -o release\MyApp.exe --icon app.ico --app "MyApp" --ver 1.0.0.0 --author "Your Name"
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /f cert.pfx /p <password> release\MyApp.exe
```

## Project layout

```text
src/           the compiler and runtime
manual/        documentation
examples/      sample apps
tests/         unit tests
vscode-waml/   VS Code extension
docs/          documentation website
build.ps1      build and test script
```

To run the docs site locally:

```powershell
cd docs
npm install
npm run dev
```

## FAQ

**Can it compile my existing web app?**
No. Waml only borrows the look of HTML and JavaScript. There's no browser engine, CSS or Node.js behind it.

## Author

Made by Nader Mahbub Khan.