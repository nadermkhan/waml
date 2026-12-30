# Build waml compiler (FASM x86-64), compile all example apps, and run full test + regression suites
param(
    [string]$FasmPath = ""
)

$ErrorActionPreference = 'Stop'

# Locate FASM.EXE cleanly (parameter -> env -> PATH -> legacy default)
if (-not $FasmPath) {
    if ($env:FASM_EXE -and (Test-Path $env:FASM_EXE)) {
        $FasmPath = $env:FASM_EXE
    } elseif ($env:FASM_DIR -and (Test-Path (Join-Path $env:FASM_DIR 'FASM.EXE'))) {
        $FasmPath = Join-Path $env:FASM_DIR 'FASM.EXE'
    } else {
        $cmd = Get-Command fasm, FASM.EXE -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($cmd) {
            $FasmPath = $cmd.Source
        } elseif (Test-Path 'C:\fasmw17335\FASM.EXE') {
            $FasmPath = 'C:\fasmw17335\FASM.EXE'
        } else {
            throw "FASM.EXE not found. Pass -FasmPath <path>, set FASM_EXE / FASM_DIR, or add fasm to PATH."
        }
    }
}

$fasmDir = Split-Path -Parent (Resolve-Path $FasmPath)
if (-not $env:INCLUDE) {
    $incDir = Join-Path $fasmDir 'INCLUDE'
    if (Test-Path $incDir) { $env:INCLUDE = $incDir }
}

Write-Host "==> Assembling waml.exe with FASM x86-64 ($FasmPath)..." -ForegroundColor Cyan
& $FasmPath src\waml.asm waml.exe
if ($LASTEXITCODE -ne 0) { throw "FASM assembly failed" }

New-Item -ItemType Directory -Force -Path build | Out-Null

Write-Host "==> Compiling waml examples to native Win64 PE64 binaries (--Werror)..." -ForegroundColor Cyan
Get-ChildItem examples\*.waml | Where-Object { $_.BaseName -notlike '*_mod' } | ForEach-Object {
    $out = Join-Path build ($_.BaseName + '.exe')
    & .\waml.exe --Werror $_.FullName -o $out
    if ($LASTEXITCODE -ne 0) { throw "waml compilation failed for $($_.Name)" }
}

Write-Host "==> Running pure FASM x86-64 assembly unit tests..." -ForegroundColor Cyan
& $FasmPath tests\unit_lifecycle_test.asm build\unit_lifecycle_test.exe
if ($LASTEXITCODE -ne 0) { throw "FASM assembly failed for tests/unit_lifecycle_test.asm" }
& .\build\unit_lifecycle_test.exe
if ($LASTEXITCODE -ne 0) { throw "Pure FASM assembly unit test suite failed with exit code $LASTEXITCODE" }

Write-Host "==> Running native CLI verification suites..." -ForegroundColor Cyan
foreach ($suite in @('cli_test.exe', 'v2_test.exe', 'ffi_test.exe', 'unicode_ns_test.exe', 'db_test.exe', 'regression_test.exe', 'str_json_test.exe', 'arena_mem_test.exe', 'os_tls_test.exe', 'float_struct_test.exe', 'tier1_lang_test.exe', 'tier2_defer_test.exe', 'tier3_opt_test.exe')) {
    & (Join-Path build $suite)
    if ($LASTEXITCODE -ne 0) { throw "Native $suite failed with exit code $LASTEXITCODE" }
}

Write-Host "==> Running live PC-to-line hardware crash stack trace E2E (tier2_crash_test.exe)..." -ForegroundColor Cyan
$crashOut = (& .\build\tier2_crash_test.exe 2>&1 | Out-String).Trim()
if ($LASTEXITCODE -eq 0 -or $crashOut -notmatch 'waml crash: exception 0xC0000005 at tier2_crash_test\.waml:6') {
    throw "Expected PC-to-line crash trace at tier2_crash_test.waml:6 (exit!=0), got exit=$LASTEXITCODE output:`n$crashOut"
}
Write-Host "[PASS] Hardware AV crash trace resolved exact source line: $crashOut"

Write-Host "==> Running Win32 Textarea >10KB UTF-8 roundtrip test (notepad_12kb_test.exe)..." -ForegroundColor Cyan
Remove-Item -ErrorAction SilentlyContinue _waml_gui_12kb_ok.txt
$proc = Start-Process -FilePath (Resolve-Path build\notepad_12kb_test.exe) -PassThru -Wait
if ($proc.ExitCode -ne 0) {
    $detail = if (Test-Path _waml_gui_12kb_ok.txt) { Get-Content _waml_gui_12kb_ok.txt -Raw } else { "no output" }
    throw "notepad_12kb_test.exe failed (exit=$($proc.ExitCode)): $detail"
}
Write-Host "[PASS] Win32 EDIT >10KB UTF-8 roundtrip: $(Get-Content _waml_gui_12kb_ok.txt -Raw)"

Write-Host "==> Running Win32 Window Lifecycle & Events E2E test (lifecycle_test.exe)..." -ForegroundColor Cyan
Remove-Item -ErrorAction SilentlyContinue _waml_lifecycle_e2e.txt
$procLc = Start-Process -FilePath (Resolve-Path build\lifecycle_test.exe) -PassThru -Wait
$expectedLc = 'LOAD|RESIZE:640x480|KEY:116|FOCUS|BLUR|DROP:C:\waml\drop_e2e.txt|CLOSE1:VETO_PREVENT|ALIVE1|CLOSE2:VETO_BOOL|ALIVE2|CLOSE3:ALLOW|UNLOAD:T0'
$actualLc = if (Test-Path _waml_lifecycle_e2e.txt) { (Get-Content _waml_lifecycle_e2e.txt -Raw).Trim() } else { '<missing>' }
if ($procLc.ExitCode -ne 0 -or $actualLc -ne $expectedLc) {
    throw "lifecycle_test.exe failed (exit=$($procLc.ExitCode))`n  expected: $expectedLc`n  actual:   $actualLc"
}
Write-Host "[PASS] Win32 Window Lifecycle & Events E2E: $actualLc"

Write-Host "==> Running Daemon Lifecycle E2E test (daemon_lifecycle_test.exe)..." -ForegroundColor Cyan
Remove-Item -ErrorAction SilentlyContinue _waml_daemon_lifecycle_e2e.txt
$procDm = Start-Process -FilePath (Resolve-Path build\daemon_lifecycle_test.exe) -PassThru -Wait
$expectedDm = 'START|TICK1|TICK2|STOP'
$actualDm = if (Test-Path _waml_daemon_lifecycle_e2e.txt) { (Get-Content _waml_daemon_lifecycle_e2e.txt -Raw).Trim() } else { '<missing>' }
if ($procDm.ExitCode -ne 0 -or $actualDm -ne $expectedDm) {
    throw "daemon_lifecycle_test.exe failed (exit=$($procDm.ExitCode))`n  expected: $expectedDm`n  actual:   $actualDm"
}
Write-Host "[PASS] Daemon Lifecycle E2E (onstart -> ontick -> onstop): $actualDm"

Write-Host "==> Running Win32 Control Events & Accelerators E2E test (events_accel_test.exe)..." -ForegroundColor Cyan
Remove-Item -ErrorAction SilentlyContinue _waml_events_accel_e2e.txt
$procEv = Start-Process -FilePath (Resolve-Path build\events_accel_test.exe) -PassThru -Wait
$expectedEv = 'START|INPUT:typed|LIST_DBL|GRID_DBL|ACCEL_SAVE|ACCEL_OPEN'
$actualEv = if (Test-Path _waml_events_accel_e2e.txt) { (Get-Content _waml_events_accel_e2e.txt -Raw).Trim() } else { '<missing>' }
if ($procEv.ExitCode -ne 0 -or $actualEv -ne $expectedEv) {
    throw "events_accel_test.exe failed (exit=$($procEv.ExitCode))`n  expected: $expectedEv`n  actual:   $actualEv"
}
Write-Host "[PASS] Win32 Control Events & Accelerators E2E: $actualEv"

Write-Host "==> Running Win32 Responsive Anchor Layout & Background Task E2E test (task_layout_test.exe)..." -ForegroundColor Cyan
Remove-Item -ErrorAction SilentlyContinue _waml_task_layout_e2e.txt
$procTl = Start-Process -FilePath (Resolve-Path build\task_layout_test.exe) -PassThru -Wait
$expectedTl = 'FILL_OK|PIN_BR_OK|TASK_UI_MARSHAL:42'
$actualTl = if (Test-Path _waml_task_layout_e2e.txt) { (Get-Content _waml_task_layout_e2e.txt -Raw).Trim() } else { '<missing>' }
if ($procTl.ExitCode -ne 0 -or $actualTl -ne $expectedTl) {
    throw "task_layout_test.exe failed (exit=$($procTl.ExitCode))`n  expected: $expectedTl`n  actual:   $actualTl"
}
Write-Host "[PASS] Win32 Responsive Layout & Background Task Actor E2E: $actualTl"

Write-Host "==> Running Win32 Dark Mode, ContextMenu & 2D Canvas/Img E2E test (dark_gfx_test.exe)..." -ForegroundColor Cyan
Remove-Item -ErrorAction SilentlyContinue _waml_dark_gfx_e2e.txt, _waml_test_img.bmp
# Generate a minimal valid 2x2 24-bit BMP for GDI+ <img> and canvas.drawImage verification
$bmpBytes = [byte[]]@(
    0x42,0x4D, 0x46,0x00,0x00,0x00, 0x00,0x00,0x00,0x00, 0x36,0x00,0x00,0x00,
    0x28,0x00,0x00,0x00, 0x02,0x00,0x00,0x00, 0x02,0x00,0x00,0x00, 0x01,0x00,0x18,0x00,
    0x00,0x00,0x00,0x00, 0x10,0x00,0x00,0x00, 0x13,0x0B,0x00,0x00, 0x13,0x0B,0x00,0x00,
    0x00,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,
    0xFF,0x00,0x00, 0x00,0xFF,0x00, 0x00,0x00,
    0x00,0x00,0xFF, 0xFF,0xFF,0xFF, 0x00,0x00
)
[System.IO.File]::WriteAllBytes((Join-Path (Get-Location) '_waml_test_img.bmp'), $bmpBytes)
$procGfx = Start-Process -FilePath (Resolve-Path build\dark_gfx_test.exe) -PassThru -Wait
$expectedGfx = 'DARK_LOAD|IMG_LOADED|CTX_PING|PAINT_OK'
$actualGfx = if (Test-Path _waml_dark_gfx_e2e.txt) { (Get-Content _waml_dark_gfx_e2e.txt -Raw).Trim() } else { '<missing>' }
Remove-Item -ErrorAction SilentlyContinue _waml_test_img.bmp
if ($procGfx.ExitCode -ne 0 -or $actualGfx -ne $expectedGfx) {
    throw "dark_gfx_test.exe failed (exit=$($procGfx.ExitCode))`n  expected: $expectedGfx`n  actual:   $actualGfx"
}
Write-Host "[PASS] Win32 Dark Mode, ContextMenu & 2D Canvas/Img E2E: $actualGfx"

Write-Host "==> Running Tier 1 UI (placeholder/disabled/readonly/Tab) & Standalone Embedded Asset E2E (tier1_ui_embed_test.exe)..." -ForegroundColor Cyan
$embedRunDir = Join-Path (Get-Location) 'build\_standalone_embed_run'
Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $embedRunDir
New-Item -ItemType Directory -Force -Path $embedRunDir | Out-Null
Copy-Item build\tier1_ui_embed_test.exe (Join-Path $embedRunDir 'tier1_ui_embed_test.exe')
$procT1 = Start-Process -FilePath (Join-Path $embedRunDir 'tier1_ui_embed_test.exe') -WorkingDirectory $embedRunDir -PassThru -Wait
$expectedT1 = 'DISABLED_OK|READONLY_OK|PLACEHOLDER_OK|TABSTOP_OK|RSRC_70B|EMBED_DRAW_OK'
$t1OutFile = Join-Path $embedRunDir '_waml_tier1_ui_e2e.txt'
$actualT1 = if (Test-Path $t1OutFile) { (Get-Content $t1OutFile -Raw).Trim() } else { '<missing>' }
Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $embedRunDir
if ($procT1.ExitCode -ne 0 -or $actualT1 -ne $expectedT1) {
    throw "tier1_ui_embed_test.exe failed (exit=$($procT1.ExitCode))`n  expected: $expectedT1`n  actual:   $actualT1"
}
Write-Host "[PASS] Tier 1 UI & Standalone PE .rsrc Embedded Asset E2E: $actualT1"

Write-Host "==> Running Tier 3 Modal <dialog> & Reactive state/{{...}} E2E (tier3_dialog_state_test.exe)..." -ForegroundColor Cyan
Remove-Item -ErrorAction SilentlyContinue _waml_tier3_dlg_state_e2e.txt
$procT3 = Start-Process -FilePath (Resolve-Path build\tier3_dialog_state_test.exe) -PassThru -Wait
$expectedT3 = 'INIT_SYNC_OK|MUT_SYNC_OK|MODAL_OPEN_OK|MODAL_DISABLED_OWNER|MODAL_REACTIVE_OK|MODAL_RETURN_OK|FINAL_SYNC_OK'
$actualT3 = if (Test-Path _waml_tier3_dlg_state_e2e.txt) { (Get-Content _waml_tier3_dlg_state_e2e.txt -Raw).Trim() } else { '<missing>' }
if ($procT3.ExitCode -ne 0 -or $actualT3 -ne $expectedT3) {
    throw "tier3_dialog_state_test.exe failed (exit=$($procT3.ExitCode))`n  expected: $expectedT3`n  actual:   $actualT3"
}
Write-Host "[PASS] Tier 3 Modal <dialog> & Reactive State E2E: $actualT3"

Write-Host "==> Running live WinHTTP + JSON E2E test against local loopback server (http_test.exe)..." -ForegroundColor Cyan
Remove-Item -ErrorAction SilentlyContinue _waml_http_url.txt
$pySrv = @'
import http.server, json, sys, urllib.parse
class H(http.server.BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_GET(self):
        u = urllib.parse.urlparse(self.path)
        if u.path == '/hello':
            qs = urllib.parse.parse_qs(u.query)
            body = json.dumps({'greeting': 'hello ' + qs.get('name',[''])[0], 'ver': int(qs.get('ver',['0'])[0])}).encode()
            self.send_response(200); self.send_header('Content-Type','application/json'); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
        elif u.path == '/large':
            body = (b'WAML' + (b'x' * 11992) + b'END!')
            self.send_response(200); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
        else:
            body = b'{"error":"not found"}'
            self.send_response(404); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
    def do_POST(self):
        n = int(self.headers.get('Content-Length', '0'))
        raw = self.rfile.read(n).decode('utf-8')
        body = json.dumps({'token': self.headers.get('X-Waml-Token',''), 'body': json.loads(raw)}).encode()
        self.send_response(201); self.send_header('Content-Type','application/json'); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
    def do_PUT(self):
        n = int(self.headers.get('Content-Length', '0'))
        raw = self.rfile.read(n).decode('utf-8')
        tok = self.headers.get('X-Waml-Token', 'none')
        body = f'PUT:{raw}:{tok}'.encode()
        self.send_response(200); self.send_header('Content-Length', str(len(body))); self.end_headers(); self.wfile.write(body)
srv = http.server.HTTPServer(('127.0.0.1', 0), H)
with open('_waml_http_url.txt', 'w', encoding='ascii') as f:
    f.write(f'http://127.0.0.1:{srv.server_port}')
for _ in range(5):
    srv.handle_request()
'@
Set-Content -Encoding ASCII _waml_http_srv.py $pySrv
$srvProc = Start-Process -FilePath python -ArgumentList '_waml_http_srv.py' -PassThru -WindowStyle Hidden
try {
    $wait = 0
    while (-not (Test-Path _waml_http_url.txt) -and $wait -lt 50) { Start-Sleep -Milliseconds 100; $wait++ }
    if (-not (Test-Path _waml_http_url.txt)) { throw "Local Python HTTP test server failed to start" }
    & .\build\http_test.exe
    if ($LASTEXITCODE -ne 0) { throw "Native http_test.exe failed with exit code $LASTEXITCODE" }
} finally {
    if ($srvProc -and -not $srvProc.HasExited) { Stop-Process -Id $srvProc.Id -Force -ErrorAction SilentlyContinue }
    Remove-Item -ErrorAction SilentlyContinue _waml_http_url.txt, _waml_http_srv.py
}

Write-Host "==> Running compiler CLI & diagnostic regression checks..." -ForegroundColor Cyan
# 1. Unknown flag after input file must fail and NOT create a file named '--chek'
Remove-Item -ErrorAction SilentlyContinue '--chek'
$badOut = & .\waml.exe examples\hello.waml --chek 2>&1 | Out-String
if ($LASTEXITCODE -eq 0 -or (Test-Path '--chek')) {
    throw "Expected --chek to fail without creating output file! Output: $badOut"
}
Write-Host "[PASS] Unknown flag --chek rejected cleanly"

# 2. Default --author must NOT stamp Nader Mahbub Khan onto user apps
$vi = (Get-Item build\hello.exe).VersionInfo
if ($vi.CompanyName -ne '' -or $vi.LegalCopyright -ne '') {
    throw "Expected empty default CompanyName/LegalCopyright, got Company='$($vi.CompanyName)' Copyright='$($vi.LegalCopyright)'"
}
Write-Host "[PASS] Default PE CompanyName & LegalCopyright are empty when --author is omitted"

# 3. >16 CLI arguments accepted without dropping trailing -o
& .\waml.exe --no-color --no-warn --no-color --no-warn --no-color --no-warn --no-color --no-warn --no-color --no-warn --no-color --no-warn --no-color --no-warn --no-color --no-warn examples\hello.waml -o build\_cli18_test.exe
if ($LASTEXITCODE -ne 0 -or -not (Test-Path build\_cli18_test.exe)) {
    throw "Expected >16 CLI arguments to succeed and write build\_cli18_test.exe"
}
Remove-Item -ErrorAction SilentlyContinue build\_cli18_test.exe
Write-Host "[PASS] >16 CLI arguments parsed without silent truncation"

# 4. Error inside imported module must report the module's filename and line number
Set-Content -Encoding UTF8 _neg_bad_mod.waml "function ok(): int { return 1; }`n// line 2`nlet broken: int = `"wrong`";"
Set-Content -Encoding UTF8 _neg_mod_main.waml "<console />`n<script>`nimport `"_neg_bad_mod.waml`";`nconsole.log(`"hi`");`n</script>"
$modDiag = & .\waml.exe --no-color --check _neg_mod_main.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_bad_mod.waml, _neg_mod_main.waml
if ($LASTEXITCODE -eq 0 -or $modDiag -notmatch '_neg_bad_mod\.waml:3:') {
    throw "Expected error diagnostic pointing to _neg_bad_mod.waml:3:, got:`n$modDiag"
}
Write-Host "[PASS] Imported module error reports exact module filename & line (_neg_bad_mod.waml:3)"

# 5. Inline onclose idioms (`return false;` and void handler) compile cleanly under --Werror
Set-Content -Encoding UTF8 _neg_close_inline.waml "<window title=`"T`" onclose=`"return false;`"></window>"
& .\waml.exe --no-color --check --Werror _neg_close_inline.waml | Out-Null
$rc1 = $LASTEXITCODE
Set-Content -Encoding UTF8 _neg_close_void.waml "<window title=`"T`" onclose=`"cleanup()`"></window>`n<script>function cleanup() { beep(); }</script>"
& .\waml.exe --no-color --check --Werror _neg_close_void.waml | Out-Null
$rc2 = $LASTEXITCODE
Remove-Item -ErrorAction SilentlyContinue _neg_close_inline.waml, _neg_close_void.waml
if ($rc1 -ne 0 -or $rc2 -ne 0) {
    throw "Expected inline onclose idioms to compile cleanly under --Werror (rc1=$rc1, rc2=$rc2)"
}
Write-Host "[PASS] Inline onclose idioms ('return false;' and void call) verified under --Werror"

# 6. Unknown struct field must fail at compile time with E0305 (no bogus suggestion on 1-char, exact match on typo)
Set-Content -Encoding UTF8 _neg_bad_struct.waml "<console />`n<script>`nstruct Pt { score: float; y: float; }`nlet p: Pt = new Pt(1.0, 2.0);`nconsole.log(String(p.z));`nconsole.log(String(p.scor));`n</script>"
$stDiag = & .\waml.exe --no-color --check _neg_bad_struct.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_bad_struct.waml
if ($LASTEXITCODE -eq 0 -or $stDiag -notmatch 'E0305' -or $stDiag -notmatch "did you mean 'score'\?" -or $stDiag -match "did you mean 'ok'\?") {
    throw "Expected scoped E0305 struct field diagnostics, got:`n$stDiag"
}
Write-Host "[PASS] Compile-time struct field safety rejects unknown fields with scoped suggestions"

# 7. Per-control HTML attribute capability validation (E0207) + order-independent <input checked type="checkbox">
Set-Content -Encoding UTF8 _neg_bad_attr.waml "<window title=`"T`">`n  <label id=`"lbl`" shield checked src=`"a.png`" type=`"password`" onclick=`"f()`">Hi</label>`n  <statusbar id=`"sb`" x=10>Ready</statusbar>`n</window>`n<script>function f() { lbl.text = `"x`"; }</script>"
$atDiag = & .\waml.exe --no-color --check _neg_bad_attr.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_bad_attr.waml
if ($LASTEXITCODE -eq 0 -or $atDiag -notmatch 'E0207' -or $atDiag -notmatch 'not supported on <label>' -or $atDiag -notmatch 'not supported on <statusbar>') {
    throw "Expected E0207 per-control attribute diagnostics, got:`n$atDiag"
}
Set-Content -Encoding UTF8 _pos_input_order.waml "<window title=`"T`">`n  <input id=`"chk`" checked type=`"checkbox`" onclick=`"f()`" />`n</window>`n<script>function f() { let b: bool = chk.checked; if (b) { beep(); } }</script>"
& .\waml.exe --no-color --check --Werror _pos_input_order.waml | Out-Null
$rcOrder = $LASTEXITCODE
Remove-Item -ErrorAction SilentlyContinue _pos_input_order.waml
if ($rcOrder -ne 0) {
    throw "Expected order-independent <input checked type=`"checkbox`"> to pass --Werror (rc=$rcOrder)"
}
Write-Host "[PASS] Per-control HTML attribute schema rejects unsupported attrs (E0207) & validates <input> order-independently"

# 8. Per-control script property/method validation (E0306)
Set-Content -Encoding UTF8 _neg_bad_ctrl_op.waml "<window title=`"T`">`n  <label id=`"lbl`">Hi</label>`n</window>`n<script>`nlbl.src = `"x.png`";`nlbl.fillRect(0, 0, 10, 10, 0);`nlet c: bool = lbl.checked;`nif (c) { beep(); }`n</script>"
$opDiag = & .\waml.exe --no-color --check _neg_bad_ctrl_op.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_bad_ctrl_op.waml
if ($LASTEXITCODE -eq 0 -or $opDiag -notmatch 'E0306' -or $opDiag -notmatch 'not supported on <label>') {
    throw "Expected E0306 per-control member diagnostics, got:`n$opDiag"
}
Write-Host "[PASS] Per-control script member safety rejects invalid .src/.fillRect/.checked on <label> (E0306)"

# 9. Tier 1 compile-time checks: E0317 (break/continue outside loop), E0207 (placeholder/readonly/disabled), E0403 (missing embed:)
Set-Content -Encoding UTF8 _neg_t1_loop.waml "<console />`n<script>`nbreak;`ncontinue;`n</script>"
$lpDiag = & .\waml.exe --no-color --check _neg_t1_loop.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_t1_loop.waml
if ($LASTEXITCODE -eq 0 -or $lpDiag -notmatch 'E0317') {
    throw "Expected E0317 for break/continue outside loop, got:`n$lpDiag"
}
Set-Content -Encoding UTF8 _neg_t1_attrs.waml "<window title=`"T`">`n  <label id=`"l`" placeholder=`"x`" disabled>Hi</label>`n  <button id=`"b`" readonly onclick=`"noop()`">Go</button>`n</window>`n<script>function noop() { l.text = `"ok`"; }</script>"
$t1AtDiag = & .\waml.exe --no-color --check _neg_t1_attrs.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_t1_attrs.waml
if ($LASTEXITCODE -eq 0 -or $t1AtDiag -notmatch 'E0207' -or $t1AtDiag -notmatch 'placeholder is only valid' -or $t1AtDiag -notmatch 'readonly is only valid') {
    throw "Expected E0207 for unsupported placeholder/disabled/readonly, got:`n$t1AtDiag"
}
Set-Content -Encoding UTF8 _neg_t1_embed.waml "<window title=`"T`">`n  <img id=`"p`" src=`"embed:does_not_exist_999.png`" />`n</window>"
$embDiag = & .\waml.exe --no-color --check _neg_t1_embed.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_t1_embed.waml
if ($LASTEXITCODE -eq 0 -or $embDiag -notmatch 'E0403') {
    throw "Expected E0403 for missing embed: asset, got:`n$embDiag"
}
Write-Host "[PASS] Tier 1 compile-time diagnostics verified (E0317 loop control, E0207 placeholder/disabled/readonly, E0403 missing embed:)"

# 10. Tier 2 compile-time checks: E0318 (top-level defer & return inside defer) + --check --json valid JSON
Set-Content -Encoding UTF8 _neg_t2_defer.waml "<console />`n<script>`ndefer console.log(`"top`");`nfunction bad(): int { defer { return 1; } return 0; }`nconsole.log(String(bad()));`n</script>"
$dfJsonRaw = & .\waml.exe --check --json _neg_t2_defer.waml 2>&1 | Out-String
$dfRc = $LASTEXITCODE
Remove-Item -ErrorAction SilentlyContinue _neg_t2_defer.waml
$dfObj = $dfJsonRaw | ConvertFrom-Json
if ($dfRc -eq 0 -or $dfObj.ok -ne $false -or @($dfObj.diagnostics | Where-Object { $_.code -eq 'E0318' }).Count -lt 2) {
    throw "Expected --check --json to report E0318 for top-level defer and return-in-defer, got:`n$dfJsonRaw"
}
$okJsonRaw = & .\waml.exe --check --json examples\tier1_ui_embed_test.waml | Out-String
$okObj = $okJsonRaw | ConvertFrom-Json
if ($LASTEXITCODE -ne 0 -or $okObj.ok -ne $true -or $okObj.controls.Count -ne 6 -or $okObj.controls[0].tag -ne '<input>') {
    throw "Expected clean --check --json metadata for tier1_ui_embed_test.waml, got:`n$okJsonRaw"
}
Write-Host "[PASS] Tier 2 compile-time E0318 (defer rules) & --check --json structured metadata verified"

# 11. Tier 3 compile-time constant folding & strength reduction proof via --check --json stats
$optJson = (& .\waml.exe --check --json examples\tier3_opt_test.waml | Out-String) | ConvertFrom-Json
if ($LASTEXITCODE -ne 0 -or $optJson.ok -ne $true -or $optJson.stats.folds -lt 8 -or $optJson.stats.strengthReductions -lt 10) {
    throw "Expected Tier 3 optimizer stats (folds>=8, strengthReductions>=10), got folds=$($optJson.stats.folds) strength=$($optJson.stats.strengthReductions)"
}
Write-Host "[PASS] Tier 3 optimizer proof: $($optJson.stats.folds) constant folds + $($optJson.stats.strengthReductions) algebraic strength reductions"

# 12. Tier 4 HTML-aligned controls E2E runtime verification (all 12 new controls/upgrades) + E0207 schema checks
Remove-Item -ErrorAction SilentlyContinue build\tier4_controls_result.txt
$t4Proc = Start-Process -FilePath .\build\tier4_controls_test.exe -PassThru
$t4Done = $t4Proc.WaitForExit(10000)
if (-not $t4Done) {
    Stop-Process -Id $t4Proc.Id -Force -ErrorAction SilentlyContinue
    throw "tier4_controls_test.exe timed out after 10s"
}
if (-not (Test-Path build\tier4_controls_result.txt)) {
    throw "tier4_controls_test.exe did not write build\tier4_controls_result.txt (exit=$($t4Proc.ExitCode))"
}
$t4Res = (Get-Content build\tier4_controls_result.txt -Raw).Trim()
Remove-Item -ErrorAction SilentlyContinue build\tier4_controls_result.txt
if ($t4Res -ne 'PASS=17 FAIL=0') {
    throw "Tier 4 controls E2E failed: $t4Res"
}
Write-Host "[PASS] Tier 4 HTML-aligned controls E2E verified ($t4Res)"

Set-Content -Encoding UTF8 _neg_t4_attrs.waml "<window title=`"T`">`n  <label id=`"l`" indeterminate note=`"x`" columns=`"A,B`" split=`"100`">Hi</label>`n</window>"
$t4Diag = & .\waml.exe --no-color --check _neg_t4_attrs.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_t4_attrs.waml
if ($LASTEXITCODE -eq 0 -or $t4Diag -notmatch 'indeterminate is only valid' -or $t4Diag -notmatch 'note is only valid' -or $t4Diag -notmatch 'columns is only valid' -or $t4Diag -notmatch 'split is only valid') {
    throw "Expected E0207 for unsupported Tier 4 attrs on <label>, got:`n$t4Diag"
}
Write-Host "[PASS] Tier 4 attribute schema (E0207) rejects indeterminate/note/columns/split on <label>"

# 13. Layer 1 (crypto, reg, sys, time, path) + Layer 2 (embedded std/* & ES6 imports) live E2E tests
& .\build\stdlib_ext_test.exe
if ($LASTEXITCODE -ne 0) {
    throw "stdlib_ext_test.exe failed with exit code $LASTEXITCODE"
}
& .\build\es6_import_test.exe
if ($LASTEXITCODE -ne 0) {
    throw "es6_import_test.exe failed with exit code $LASTEXITCODE"
}
# True single-binary isolation proof: copy ONLY waml.exe (NO std/ folder!) into an empty %TEMP% dir and compile ES6 std.* imports!
$isoDir = Join-Path $env:TEMP ("_waml_iso_" + [guid]::NewGuid().ToString("N").Substring(0,8))
New-Item -ItemType Directory -Force -Path $isoDir | Out-Null
try {
    Copy-Item .\waml.exe (Join-Path $isoDir "waml.exe")
    $isoSrc = Join-Path $isoDir "solo.waml"
    $isoOut = Join-Path $isoDir "solo.exe"
    Set-Content -Encoding UTF8 $isoSrc "<console />`n<script>`nimport { sha256 } from std.crypto;`nimport * as net from std.net;`nconsole.log(net.extractHost(`"https://waml.dev/docs`") + `":`" + sha256(`"hello`").slice(0, 8));`n</script>"
    Push-Location $isoDir
    & .\waml.exe --no-color --Werror solo.waml -o solo.exe
    $isoRc = $LASTEXITCODE
    $isoRunOut = if ($isoRc -eq 0) { (& .\solo.exe | Out-String).Trim() } else { '' }
    Pop-Location
    if ($isoRc -ne 0 -or $isoRunOut -ne 'waml.dev:2cf24dba') {
        throw "Single-binary waml.exe (no std/ folder) failed: rc=$isoRc out='$isoRunOut'"
    }
    Write-Host "[PASS] Single-binary waml.exe isolation (zero external std/ files) verified ($isoRunOut)"
} finally {
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $isoDir
}

# Negative ES6 import checks: duplicate binding collision (E0311) & typo suggestion (E0305)
Set-Content -Encoding UTF8 _neg_es6_dup.waml "<console />`n<script>`nimport { sha256 } from std.crypto;`nimport { sha256 } from std.crypto;`nconsole.log(sha256(`"a`"));`n</script>"
$dupDiag = & .\waml.exe --no-color --check _neg_es6_dup.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_es6_dup.waml
if ($LASTEXITCODE -eq 0 -or $dupDiag -notmatch 'E0311') {
    throw "Expected E0311 duplicate ES6 import binding error, got:`n$dupDiag"
}
Set-Content -Encoding UTF8 _neg_es6_typo.waml "<console />`n<script>`nimport { sha255 } from std.crypto;`nconsole.log(sha255(`"a`"));`n</script>"
$typoDiag = & .\waml.exe --no-color --check _neg_es6_typo.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_es6_typo.waml
if ($LASTEXITCODE -eq 0 -or $typoDiag -notmatch 'E0305' -or $typoDiag -notmatch "did you mean 'sha256'\?") {
    throw "Expected E0305 + did you mean 'sha256'? for typo import, got:`n$typoDiag"
}
Write-Host "[PASS] ES6 import collision safety (E0311) & typo suggestion (E0305 -> sha256) verified"

# 14. Tier 5 Reactive State Fixes, Control Bug Fixes & 8 New Native Controls/Modes E2E + E0207 schema
Remove-Item -ErrorAction SilentlyContinue build\tier5_result.txt
$t5Proc = Start-Process -FilePath .\build\tier5_state_controls_test.exe -PassThru
$t5Done = $t5Proc.WaitForExit(10000)
if (-not $t5Done) {
    Stop-Process -Id $t5Proc.Id -Force -ErrorAction SilentlyContinue
    throw "tier5_state_controls_test.exe timed out after 10s"
}
if (-not (Test-Path build\tier5_result.txt)) {
    throw "tier5_state_controls_test.exe did not write build\tier5_result.txt (exit=$($t5Proc.ExitCode))"
}
$t5Res = (Get-Content build\tier5_result.txt -Raw).Trim()
Remove-Item -ErrorAction SilentlyContinue build\tier5_result.txt
if ($t5Res -ne 'PASS=35 FAIL=0') {
    throw "Tier 5 state & controls E2E failed: $t5Res"
}
Write-Host "[PASS] Tier 5 reactive state, dialog, DPI/splitter fixes & 8 new native controls E2E verified ($t5Res)"

Set-Content -Encoding UTF8 _neg_t5_attrs.waml "<window title=`"T`">`n  <label id=`"l`" editable checkboxes parts=`"100,-1`" bg=`"#112233`" mode=`"time`">Hi</label>`n  <button id=`"b`" ondrop=`"f()`" onclick=`"f()`">Go</button>`n</window>`n<script>function f() { l.text = `"x`"; }</script>"
$t5Diag = & .\waml.exe --no-color --check _neg_t5_attrs.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_t5_attrs.waml
if ($LASTEXITCODE -eq 0 -or $t5Diag -notmatch 'editable is only valid' -or $t5Diag -notmatch 'checkboxes is only valid' -or $t5Diag -notmatch 'parts is only valid' -or $t5Diag -notmatch 'bg and border are only valid' -or $t5Diag -notmatch 'ondrop is only valid' -or $t5Diag -notmatch 'mode is only valid') {
    throw "Expected E0207 for unsupported Tier 5 attrs, got:`n$t5Diag"
}
Write-Host "[PASS] Tier 5 attribute schema (E0207) rejects editable/checkboxes/parts/bg/ondrop/mode on wrong controls"

Remove-Item -ErrorAction SilentlyContinue _waml_tmp_test.txt, _waml_big_test.txt, _waml_*_test.txt, _waml_gui_12kb_ok.txt, _waml_lifecycle_e2e.txt, _waml_daemon_lifecycle_e2e.txt, _waml_events_accel_e2e.txt, _waml_task_layout_e2e.txt, _waml_dark_gfx_e2e.txt, _waml_tier3_dlg_state_e2e.txt, _waml_http_url.txt

Write-Host "==> Build & full verification succeeded!" -ForegroundColor Green
exit 0
