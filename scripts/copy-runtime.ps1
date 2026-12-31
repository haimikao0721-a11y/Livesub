$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$outDir = Join-Path $root "build\native"
$bin = $env:LIVESUB_LLVM_BIN
if (-not $bin) {
  $clang = Get-Command clang++ -ErrorAction SilentlyContinue
  if ($clang) { $bin = Split-Path $clang.Source }
}
if (-not $bin) {
  throw "找不到 LLVM-MinGW bin 目录，请设置 LIVESUB_LLVM_BIN"
}
Copy-Item (Join-Path $bin "libc++.dll") (Join-Path $outDir "libc++.dll") -Force
Copy-Item (Join-Path $bin "libunwind.dll") (Join-Path $outDir "libunwind.dll") -Force
Write-Host "已复制运行库到 $outDir"
