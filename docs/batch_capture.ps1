# batch_all.ps1 - Capture all Vk_*.exe via batch_dxgi.exe, then assemble GIF
param(
    [int]$Frames = 30,
    [int]$FPS = 25
)

$ErrorActionPreference = 'Stop'
$batchExe = 'c:\Users\86178\.trae-cn\work\6a6dd51d4d757867a1a1b1c6\batch_dxgi.exe'
$exeDir = 'E:\AI\highperformance\drawengine\thorvg.example\builddir_example\src'
$outDir = 'c:\Users\86178\.trae-cn\work\6a6dd51d4d757867a1a1b1c6\gallery_real'
$tmpDir = Join-Path $outDir 'tmp'

# Clean & create
if (Test-Path $outDir) { Remove-Item -Recurse -Force $outDir }
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
New-Item -ItemType Directory -Force -Path $tmpDir | Out-Null

$exes = Get-ChildItem $exeDir -Filter 'Vk_*.exe' | Sort-Object Name
Write-Host "Found $($exes.Count) Vk_*.exe | $Frames frames @ $($FPS)fps | -> $outDir"
$ok = 0; $skip = 0

for ($i = 0; $i -lt $exes.Count; $i++) {
    $exe = $exes[$i]
    $short = $exe.Name -replace 'Vk_', '' -replace '\.exe', ''
    $fn = '{0:D2}_{1}' -f ($i+1), $short

    Write-Host -NoNewline "[$($i+1)/$($exes.Count)] $short "
    
    # Kill any running instance
    $procName = $exe.BaseName
    Get-Process -Name $procName -ErrorAction SilentlyContinue | Stop-Process -Force 2>$null
    Start-Sleep -Milliseconds 300

    $tmpRaw = Join-Path $tmpDir "$fn.raw"
    $result = & $batchExe $exe.FullName $tmpRaw $Frames $FPS 2>&1
    $resultStr = $result -join ' '

    # Extract frame count from "OK: N frames"
    if ($resultStr -match 'OK: (\d+) frames') {
        $nf = [int]$Matches[1]
        # Rename tmp to output
        $finalRaw = Join-Path $outDir "$fn.raw"
        Move-Item -Force $tmpRaw $finalRaw
        Write-Host "=> $nf frames" -ForegroundColor Green
        $ok++
    }
    else {
        Write-Host "=> FAIL / NO_WINDOW" -ForegroundColor Yellow
        $skip++
        if (Test-Path $tmpRaw) { Remove-Item $tmpRaw }
    }
}

# Cleanup
if (Test-Path $tmpDir) { Remove-Item -Recurse -Force $tmpDir }

Write-Host "`nDone: $ok OK, $skip skipped. Output: $outDir"

# Assemble GIF
Write-Host "`nAssembling GIF..."
python 'c:\Users\86178\.trae-cn\work\6a6dd51d4d757867a1a1b1c6\assemble_slideshow.py' $outDir 'e:\AI\highperformance\drawengine\thorvg-v2\thorvg_slideshow.gif'
Write-Host "GIF done!"
