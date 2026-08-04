# ThorVG 快速编译脚本
# 要求: Visual Studio 2022, Python 3.13 (with ninja)
# 用法: .\build.ps1 [Release|Debug]

param([string]$Config = "Release")

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$vsPath = "${env:ProgramFiles}\Microsoft Visual Studio\2022\Community"
$sdkVer = "10.0.26100.0"
$sdkInc = "${env:ProgramFiles(x86)}\Windows Kits\10\Include\$sdkVer"
$sdkLib = "${env:ProgramFiles(x86)}\Windows Kits\10\Lib\$sdkVer"
$ninja = "$env:LOCALAPPDATA\Programs\Python\Python313\Scripts\ninja.exe"
$buildDir = "$root\build_glvk"

Write-Host "=== ThorVG Build: $Config ===" -ForegroundColor Cyan
Write-Host "Source: $root" -ForegroundColor Gray
Write-Host "Build:  $buildDir" -ForegroundColor Gray

# Launch VS dev shell and build
& "$vsPath\Common7\Tools\Launch-VsDevShell.ps1" -SkipAutomaticLocation -Arch amd64
$env:INCLUDE = "$sdkInc\ucrt;$sdkInc\um;$sdkInc\shared;$env:INCLUDE"
$env:LIB = "$vsPath\VC\Tools\MSVC\14.44.35207\lib\x64;$sdkLib\ucrt\x64;$sdkLib\um\x64;$env:LIB"

& $ninja -C $buildDir
if ($LASTEXITCODE -eq 0) {
    Write-Host "`n=== BUILD SUCCESS ===" -ForegroundColor Green
    Write-Host "Output: $buildDir\src\thorvg-1.dll" -ForegroundColor Gray
    
    # Deploy to bench2
    $src = "$buildDir\src\thorvg-1.dll"
    $dst = "$root\build_bench2\thorvg-1.dll"
    if (Test-Path $src) {
        Copy-Item $src "$dst.tmp" -Force
        Move-Item "$dst.tmp" $dst -Force
        Write-Host "Deployed: $dst" -ForegroundColor Gray
    }
} else {
    Write-Host "`n=== BUILD FAILED ===" -ForegroundColor Red
    exit 1
}
