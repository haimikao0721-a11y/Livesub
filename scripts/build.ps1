$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root "build"
New-Item -ItemType Directory -Force -Path $build | Out-Null

$clang = Get-Command clang++ -ErrorAction SilentlyContinue
if (-not $clang) {
  $candidates = @(
    "$env:LOCALAPPDATA\Microsoft\WinGet\Packages"
  )
  $found = Get-ChildItem -Path $candidates -Recurse -Filter "clang++.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($found) {
    $env:PATH = "$(Split-Path $found.FullName);$env:PATH"
  }
}

$qtPrefix = "C:\Qt\6.8.3\llvm-mingw_64"
if (Test-Path $qtPrefix) {
  $env:CMAKE_PREFIX_PATH = $qtPrefix
}
cmake -S $root -B $build -G "Ninja" -DCMAKE_PREFIX_PATH="$qtPrefix"
if ($LASTEXITCODE -ne 0) {
  cmake -S $root -B $build -G "MinGW Makefiles"
}
cmake --build $build --config Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
ctest --test-dir $build --output-on-failure
