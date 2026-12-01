# Verifies that the packaged C++ build works as a drop-in replacement for the
# deployed Java installation: it runs with the Java config.txt next to the exe.
param(
  [string]$Dist = "$PSScriptRoot\..\..\dist\LizzieYzyCpp",
  [string]$FoxDist = "C:\Users\10632\Desktop\LizzieYzy-FoxDist"
)

$ErrorActionPreference = "Stop"
$distPath = (Resolve-Path $Dist).Path
if (-not (Test-Path $FoxDist)) {
  Write-Host "SKIPPED: $FoxDist not found"
  exit 0
}

$work = Join-Path $env:TEMP ("lizzie_dropin_" + $PID)
if (Test-Path $work) { Remove-Item $work -Recurse -Force }
Copy-Item $distPath $work -Recurse

# Use the Java installation's own configuration next to the exe.
$javaConfig = Join-Path $FoxDist "config.txt"
if (Test-Path $javaConfig) {
  Copy-Item $javaConfig (Join-Path $work "config.txt") -Force
} else {
  Write-Host "SKIPPED: no config.txt in $FoxDist"
  Remove-Item $work -Recurse -Force
  exit 0
}

$env:PATH = "D:\Qt\6.8.0\msvc2022_64\bin;" + $env:PATH
Push-Location $work
try {
  $output = & (Join-Path $work "lizzie.exe") --smoke 2>&1
} finally {
  Pop-Location
}
$output | Select-String "config:|theme:|smoke saved" | ForEach-Object { $_.Line }

$text = ($output | Out-String)
$configOk = $text.Contains("config: ok=1")
$engines = 0
if ($text -match "engines=(\d+)") { $engines = [int]$Matches[1] }
$saved = $text.Contains("smoke saved=1")
$soundOk = $text.Contains("sound: available=1")

$ok = $true
if (-not $configOk) { Write-Host "[FAIL] config not loaded"; $ok = $false }
if ($engines -lt 1) { Write-Host "[FAIL] no engines from the Java config"; $ok = $false }
if (-not $saved) { Write-Host "[FAIL] smoke image not produced"; $ok = $false }
if (-not $soundOk) { Write-Host "[FAIL] sound effects missing"; $ok = $false }

Remove-Item $work -Recurse -Force -ErrorAction SilentlyContinue
if ($ok) {
  Write-Host "[PASS] drop-in replacement works with the Java config ($engines engines)"
  exit 0
}
exit 1
