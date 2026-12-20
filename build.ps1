# Build + test không cần CMake (chỉ cần g++ trong PATH, vd MSYS2 ucrt64).
# Dùng:  .\build.ps1            -> build + chạy test
#        .\build.ps1 -Asan      -> thêm sanitizer (address,undefined) nếu g++ hỗ trợ
#        .\build.ps1 -Run       -> build xong chạy luôn app
param([switch]$Asan, [switch]$Run)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

$flags = @('-std=c++17', '-Wall', '-Wextra', '-Wpedantic', '-Isrc', '-Itests')
if ($Asan) { $flags += '-fsanitize=address,undefined' }

New-Item -ItemType Directory -Force build | Out-Null
$domain = @(Get-ChildItem src\domain -Recurse -Filter *.cpp | ForEach-Object FullName)
$infra  = @(Get-ChildItem src\infrastructure -Recurse -Filter *.cpp | ForEach-Object FullName)
$ui     = @(Get-ChildItem src\presentation -Recurse -Filter *.cpp | ForEach-Object FullName)
$tests  = @(Get-ChildItem tests -Filter *.cpp | ForEach-Object FullName)

Write-Host '== build parking_tests (domain + fakes + infra_real cho MC2/YC3) =='
& g++ @flags @tests @domain @infra -o build\parking_tests.exe
if ($LASTEXITCODE) { exit $LASTEXITCODE }

Write-Host '== build parking_app =='
& g++ @flags src\main.cpp @ui @domain @infra -o build\parking_app.exe
if ($LASTEXITCODE) { exit $LASTEXITCODE }

Write-Host '== run tests =='
& .\build\parking_tests.exe
if ($LASTEXITCODE) { exit $LASTEXITCODE }

if ($Run) { & .\build\parking_app.exe }
