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
foreach ($suite in @('cli_test.exe', 'v2_test.exe', 'ffi_test.exe', 'unicode_ns_test.exe', 'db_test.exe', 'regression_test.exe', 'str_json_test.exe', 'arena_mem_test.exe', 'os_tls_test.exe', 'float_struct_test.exe')) {
    & (Join-Path build $suite)
    if ($LASTEXITCODE -ne 0) { throw "Native $suite failed with exit code $LASTEXITCODE" }
}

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

# 6. Unknown struct field must fail at compile time with E0305
Set-Content -Encoding UTF8 _neg_bad_struct.waml "<console />`n<script>`nstruct Pt { x: float; y: float; }`nlet p: Pt = new Pt(1.0, 2.0);`nconsole.log(String(p.z));`n</script>"
$stDiag = & .\waml.exe --no-color --check _neg_bad_struct.waml 2>&1 | Out-String
Remove-Item -ErrorAction SilentlyContinue _neg_bad_struct.waml
if ($LASTEXITCODE -eq 0 -or $stDiag -notmatch 'E0305') {
    throw "Expected compile-time E0305 on unknown struct field p.z, got:`n$stDiag"
}
Write-Host "[PASS] Compile-time struct field safety rejects unknown field with E0305"

Remove-Item -ErrorAction SilentlyContinue _waml_tmp_test.txt, _waml_big_test.txt, _waml_*_test.txt, _waml_gui_12kb_ok.txt, _waml_lifecycle_e2e.txt, _waml_daemon_lifecycle_e2e.txt, _waml_events_accel_e2e.txt, _waml_task_layout_e2e.txt, _waml_dark_gfx_e2e.txt, _waml_http_url.txt

Write-Host "==> Build & full verification succeeded!" -ForegroundColor Green
exit 0
