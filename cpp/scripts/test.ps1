param(
  [string]$QtBin = "D:\Qt\6.8.0\msvc2022_64\bin",
  [string]$CMake = "D:\bin\cmake.exe",
  [string]$Theme = ""
)

$ErrorActionPreference = "Stop"
$cpp = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$build = Join-Path $cpp "build"
$release = Join-Path $build "Release"
$env:PATH = "$QtBin;$env:PATH"
if ([string]::IsNullOrEmpty($Theme)) {
  $Theme = Join-Path (Split-Path $cpp -Parent) "src\main\resources\assets\newtheme"
}

Write-Host "== build =="
& $CMake --build $build --config Release
if ($LASTEXITCODE -ne 0) { throw "build failed" }

$tests = @(
  @{ Name = "lizzie_rules_test"; Args = @() },
  @{ Name = "game_tree_test"; Args = @() },
  @{ Name = "sgf_tree_test"; Args = @() },
  @{ Name = "gib_test"; Args = @() },
  @{ Name = "coordinate_test"; Args = @() },
  @{ Name = "feidao_test"; Args = @() },
  @{ Name = "feidao_demo"; Args = @() },
  @{ Name = "handicap_test"; Args = @() },
  @{ Name = "analysis_test"; Args = @() },
  @{ Name = "config_java_test"; Args = @() },
  @{ Name = "theme_test"; Args = @($Theme) },
  @{ Name = "tsumego_progress_test"; Args = @() },
  @{ Name = "readboard_test"; Args = @() },
  @{ Name = "gtp_engine_test"; Args = @() },
  @{ Name = "leelaz_test"; Args = @() },
  @{ Name = "ui_teardown_test"; Args = @() },
  @{ Name = "ui_fox_test"; Args = @() },
  @{ Name = "ui_engine_test"; Args = @() },
  @{ Name = "ui_workspace_test"; Args = @() },
  @{ Name = "ui_browser_test"; Args = @() },
  @{ Name = "ui_panels_test"; Args = @() },
  @{ Name = "ui_smoke_test"; Args = @() }
)

$failures = 0
foreach ($test in $tests) {
  $exe = Join-Path $release ($test.Name + ".exe")
  if (-not (Test-Path $exe)) {
    Write-Warning "$($test.Name) not built"
    $failures++
    continue
  }
  if ($test.Name -eq "ui_smoke_test") { $env:QT_QPA_PLATFORM = "offscreen" }
  $output = & $exe @($test.Args) 2>&1
  $code = $LASTEXITCODE
  $last = ($output | Select-Object -Last 1)
  if ($code -eq 0) {
    Write-Host ("[PASS] {0} - {1}" -f $test.Name, $last) -ForegroundColor Green
  } else {
    Write-Host ("[FAIL] {0} - {1}" -f $test.Name, $last) -ForegroundColor Red
    $output | Select-Object -Last 6 | ForEach-Object { Write-Host "    $_" }
    $failures++
  }
  Remove-Item Env:\QT_QPA_PLATFORM -ErrorAction SilentlyContinue
}

Write-Host ""
if ($failures -eq 0) {
  Write-Host "ALL TEST SUITES PASSED" -ForegroundColor Green
} else {
  Write-Host "$failures test suite(s) failed" -ForegroundColor Red
  exit 1
}
