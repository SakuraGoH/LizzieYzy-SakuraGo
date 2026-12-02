param(
  [string]$QtBin = "D:\Qt\6.8.0\msvc2022_64\bin",
  [string]$CMake = "D:\bin\cmake.exe",
  [string]$OutDir = "",
  [string]$ConfigSource = "",
  [switch]$Zip
)

$ErrorActionPreference = "Stop"
$cpp = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$build = Join-Path $cpp "build"
if ([string]::IsNullOrEmpty($OutDir)) {
  $OutDir = Join-Path (Split-Path $cpp -Parent) "dist\LizzieYzyCpp"
}

Write-Host "== configure =="
& $CMake -S $cpp -B $build -G "Visual Studio 18 2026" -A x64 `
  -DLIZZIE_WITH_QT=ON -DCMAKE_PREFIX_PATH=(Split-Path $QtBin)

Write-Host "== build =="
& $CMake --build $build --config Release --target lizzie_qt
if ($LASTEXITCODE -ne 0) { throw "build failed" }

Write-Host "== assemble $OutDir =="
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Copy-Item (Join-Path $build "Release\lizzie_qt.exe") (Join-Path $OutDir "lizzie.exe") -Force

$windeployqt = Join-Path $QtBin "windeployqt.exe"
if (Test-Path $windeployqt) {
  & $windeployqt --release --no-translations --no-system-d3d-compiler --no-opengl-sw `
    (Join-Path $OutDir "lizzie.exe")
} else {
  Write-Warning "windeployqt not found at $windeployqt"
}

$qtTranslations = Join-Path (Split-Path $QtBin) "translations\qtbase_zh_CN.qm"
if (Test-Path $qtTranslations) {
  $translationDest = Join-Path $OutDir "translations"
  New-Item -ItemType Directory -Force -Path $translationDest | Out-Null
  Copy-Item $qtTranslations $translationDest -Force
  Write-Host "Qt Chinese translation copied"
}

$readboardSources = @(
  (Join-Path (Split-Path $cpp -Parent) "readboard"),
  (Join-Path ([Environment]::GetFolderPath("Desktop")) "LizzieYzy-FoxDist\readboard")
)
foreach ($readboardSource in $readboardSources) {
  if (Test-Path (Join-Path $readboardSource "readboard.exe")) {
    $readboardDest = Join-Path $OutDir "readboard"
    New-Item -ItemType Directory -Force -Path $readboardDest | Out-Null
    Copy-Item (Join-Path $readboardSource "*") $readboardDest -Recurse -Force
    Write-Host "readboard tool copied"
    break
  }
}

$assets = Join-Path (Split-Path $cpp -Parent) "src\main\resources\assets"
$themeDest = Join-Path $OutDir "assets"
New-Item -ItemType Directory -Force -Path $themeDest | Out-Null
Copy-Item (Join-Path $assets "newtheme") (Join-Path $themeDest "newtheme") -Recurse -Force
Get-ChildItem -Path $assets -Filter *.png | Copy-Item -Destination $themeDest -Force

if ([string]::IsNullOrEmpty($ConfigSource)) {
  $candidates = @(
    (Join-Path (Split-Path $cpp -Parent) "LizzieYzy-FoxDist\config.txt"),
    (Join-Path ([Environment]::GetFolderPath("Desktop")) "LizzieYzy-FoxDist\config.txt")
  )
  foreach ($candidate in $candidates) {
    if (Test-Path $candidate) { $ConfigSource = $candidate; break }
  }
}
if (-not [string]::IsNullOrEmpty($ConfigSource) -and (Test-Path $ConfigSource)) {
  Copy-Item $ConfigSource (Join-Path $OutDir "config.txt") -Force
  Write-Host "config.txt copied from $ConfigSource"
} else {
  $template = Join-Path $cpp "packaging\config.template.txt"
  if (Test-Path $template) {
    Copy-Item $template (Join-Path $OutDir "config.txt") -Force
    Write-Host "default config.txt written from template"
  }
}
New-Item -ItemType Directory -Force -Path (Join-Path $OutDir "save") | Out-Null
$soundSource = Join-Path ([Environment]::GetFolderPath("Desktop")) "LizzieYzy-FoxDist\sound"
if (Test-Path $soundSource) {
  Copy-Item $soundSource (Join-Path $OutDir "sound") -Recurse -Force
  Write-Host "sound effects copied"
}

if ($Zip) {
  $zipPath = Join-Path (Split-Path $OutDir -Parent) ("LizzieYzyCpp-" + (Get-Date -Format "yyyyMMdd") + ".zip")
  if (Test-Path $zipPath) { Remove-Item $zipPath -Force }
  Compress-Archive -Path (Join-Path $OutDir "*") -DestinationPath $zipPath -CompressionLevel Optimal
  Write-Host "zip: $zipPath"
}

Write-Host "== done: $OutDir =="