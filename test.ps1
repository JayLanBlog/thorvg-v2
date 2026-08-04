# ThorVG 测试脚本 - 运行编译后自动测试
# 要求: 先运行 build.ps1
# 用法: .\test.ps1 [quick|full]

param([string]$Mode = "quick")

$ErrorActionPreference = "Continue"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$base = "$root\build_bench2"

Write-Host "=== ThorVG Test: $Mode ===" -ForegroundColor Cyan

# Quick: 跑 benchmark 全后端 200帧
# Full: 额外跑 example 全量测试
if ($Mode -eq "quick") {
    Write-Host "`n--- Running benchmark (200 frames, all backends) ---" -ForegroundColor Yellow
    $proc = Start-Process "$base\thorvg_benchmark.exe" -ArgumentList "--frames","200","--backend","all" -Wait -NoNewWindow -PassThru
    if ($proc.ExitCode -eq 0) {
        Write-Host "Benchmark PASS" -ForegroundColor Green
    } else {
        Write-Host "Benchmark FAILED (exit=$($proc.ExitCode))" -ForegroundColor Red
    }
} elseif ($Mode -eq "full") {
    Write-Host "`n--- Running benchmark ---" -ForegroundColor Yellow
    & "$base\thorvg_benchmark.exe" --frames 200 --backend all
    
    Write-Host "`n--- Testing Examples ---" -ForegroundColor Yellow
    $exampleBase = "E:\AI\highperformance\drawengine\thorvg.example\builddir_example\src"
    $tests = Get-ChildItem $exampleBase -Filter "*.exe" | Sort-Object Name
    $pass = 0; $fail = 0
    foreach ($t in $tests) {
        try {
            $proc = Start-Process $t.FullName -PassThru -WindowStyle Normal
            Start-Sleep 1
            if (-not $proc.HasExited) { $proc.Kill(); $pass++ }
            else {
                if ($proc.ExitCode -ne 0) { Write-Host "  FAIL: $($t.Name) exit=$($proc.ExitCode)" -ForegroundColor Red; $fail++ }
                else { $pass++ }
            }
        } catch { Write-Host "  ERR: $($t.Name)" -ForegroundColor Red; $fail++ }
        Start-Sleep -Milliseconds 200
    }
    Write-Host "Examples: $pass PASS, $fail FAIL" -ForegroundColor $(if($fail -eq 0){'Green'}else{'Red'})
}

Write-Host "`n=== DONE ===" -ForegroundColor Green
