# Build Wintape compiler (FASM x86-64) and compile all example apps to native PE64 binaries
$ErrorActionPreference = 'Stop'

$fasm = 'C:\fasmw17335\FASM.EXE'
$env:INCLUDE = 'C:\fasmw17335\INCLUDE'

Write-Host "==> Assembling wintape.exe with FASM x86-64..." -ForegroundColor Cyan
& $fasm src\wintape.asm wintape.exe
if ($LASTEXITCODE -ne 0) { throw "FASM assembly failed" }

New-Item -ItemType Directory -Force -Path build | Out-Null

Write-Host "==> Compiling Wintape examples to native Win64 PE64 binaries..." -ForegroundColor Cyan
Get-ChildItem examples\*.wt | Where-Object { $_.BaseName -notlike '*_mod' } | ForEach-Object {
    $out = Join-Path build ($_.BaseName + '.exe')
    & .\wintape.exe --Werror $_.FullName -o $out
    if ($LASTEXITCODE -ne 0) { throw "Wintape compilation failed for $($_.Name)" }
}

Write-Host "==> Running native CLI verification suites..." -ForegroundColor Cyan
& .\build\cli_test.exe
if ($LASTEXITCODE -ne 0) { throw "Native cli_test failed with exit code $LASTEXITCODE" }
& .\build\v2_test.exe
if ($LASTEXITCODE -ne 0) { throw "Native v2_test failed with exit code $LASTEXITCODE" }
& .\build\ffi_test.exe
if ($LASTEXITCODE -ne 0) { throw "Native ffi_test failed with exit code $LASTEXITCODE" }
Remove-Item -ErrorAction SilentlyContinue _wintape_tmp_test.txt

Write-Host "==> Build & verification succeeded!" -ForegroundColor Green
