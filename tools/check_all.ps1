# Chạy toàn bộ kiểm tra trên Windows: .\tools\check_all.ps1
# Cần g++ trong PATH; clang (ASan+UBSan) và dotnet là tùy chọn, thiếu thì bỏ qua và báo.
$ErrorActionPreference = 'Continue'  # PS 5.1 coi stderr cua exe la loi; dung ma thoat de xet
Set-Location (Split-Path $PSScriptRoot)
New-Item -ItemType Directory -Force build | Out-Null

$src = @(Get-ChildItem src\domain, src\infrastructure, src\presentation -Recurse -Filter *.cpp | ForEach-Object FullName)
$tests = @(Get-ChildItem tests -Filter *.cpp | ForEach-Object FullName)
$flags = @('-std=c++17', '-Wall', '-Wextra', '-Wpedantic', '-Isrc', '-Itests')
$failed = @()

function Test-Step($name) { if ($LASTEXITCODE) { $script:failed += $name } }

Write-Host '== 1. build + test (g++) =='
& g++ @flags @tests @src -o build\parking_tests.exe
Test-Step 'build'
& .\build\parking_tests.exe | Select-Object -Last 1
Test-Step 'test'

Write-Host '== 2. ro ri bo nho =='
# -static để mọi cấp phát của libstdc++ cũng đi qua bộ đếm
& g++ @flags -g -static '-Dmain=run_all_tests' -c tests\test_main.cpp -o build\leak_main.o
Test-Step 'leak compile'
$others = @($tests | Where-Object { $_ -notlike '*test_main.cpp' })
& g++ @flags -g -static tools\leak_check.cpp build\leak_main.o @others @src -o build\leak_check.exe
Test-Step 'leak link'
& .\build\leak_check.exe | Out-Null
Test-Step 'leak check'
& .\build\leak_check.exe --selftest 2>$null | Out-Null
if ($LASTEXITCODE -eq 0) { $failed += 'leak selftest (bo dem khong bat duoc ro ri co y)' }

Write-Host '== 3. ASan + UBSan (clang) =='
$clang = 'C:\msys64\clang64\bin'
if (Test-Path "$clang\clang++.exe") {
    $env:PATH = "$clang;$env:PATH"
    & "$clang\clang++.exe" @flags -g '-fsanitize=address,undefined' '-fno-sanitize-recover=undefined' @tests @src -o build\san_tests.exe
    Test-Step 'sanitizer compile'
    & .\build\san_tests.exe | Select-Object -Last 1
    Test-Step 'sanitizer run'
} else { Write-Host 'BO QUA: khong co clang' }

Write-Host '== 4. C# =='
if (Get-Command dotnet -ErrorAction SilentlyContinue) {
    & dotnet test port_csharp\Parking.Translation.Tests
    Test-Step 'dotnet test'
} else { Write-Host 'BO QUA: khong co dotnet' }

if ($failed.Count) { Write-Host "THAT BAI: $($failed -join ', ')"; exit 1 }
Write-Host 'TAT CA KIEM TRA DA DAT'
