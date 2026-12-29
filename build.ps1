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

Write-Host "==> Running native CLI verification suites..." -ForegroundColor Cyan
foreach ($suite in @('cli_test.exe', 'v2_test.exe', 'ffi_test.exe', 'unicode_ns_test.exe', 'db_test.exe', 'regression_test.exe')) {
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

Remove-Item -ErrorAction SilentlyContinue _waml_tmp_test.txt, _waml_big_test.txt, _waml_*_test.txt, _waml_gui_12kb_ok.txt

Write-Host "==> Build & full verification succeeded!" -ForegroundColor Green
exit 0
