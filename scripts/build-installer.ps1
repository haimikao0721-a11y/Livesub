$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $root "build\native"
$distDir = Join-Path $root "dist"
$stageDir = Join-Path $distDir "stage"
$payloadDir = Join-Path $stageDir "payload"
$version = (Get-Content (Join-Path $root "VERSION") -Raw).Trim()
$setupName = "LiveSub-$version-Setup.exe"

if (-not (Test-Path (Join-Path $buildDir "LiveSub.exe"))) {
  throw "请先运行 scripts/build.ps1 生成 LiveSub.exe"
}

$bin = $env:LIVESUB_LLVM_BIN
if (-not $bin) {
  $clang = Get-Command clang++ -ErrorAction SilentlyContinue
  if ($clang) { $bin = Split-Path $clang.Source }
}
if ($bin) {
  Copy-Item (Join-Path $bin "libc++.dll") (Join-Path $buildDir "libc++.dll") -Force
  Copy-Item (Join-Path $bin "libunwind.dll") (Join-Path $buildDir "libunwind.dll") -Force
}

if (Test-Path $stageDir) {
  Remove-Item $stageDir -Recurse -Force
}
New-Item -ItemType Directory -Force -Path (Join-Path $payloadDir "app") | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $payloadDir "helpers") | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $payloadDir "docs") | Out-Null
New-Item -ItemType Directory -Force -Path $distDir | Out-Null

$qtRoot = "C:\Qt\6.8.3\llvm-mingw_64"
$windeployqt = Join-Path $qtRoot "bin\windeployqt.exe"
if (Test-Path $windeployqt) {
  $env:PATH = (Join-Path $qtRoot "bin") + ";" + $env:PATH
  & $windeployqt --release --no-translations --no-compiler-runtime (Join-Path $buildDir "LiveSub.exe") | Out-Null
}
if (-not (Test-Path (Join-Path $buildDir "Qt6Widgets.dll")) -and (Test-Path (Join-Path $qtRoot "bin\Qt6Widgets.dll"))) {
  Copy-Item (Join-Path $qtRoot "bin\Qt6Core.dll") $buildDir -Force
  Copy-Item (Join-Path $qtRoot "bin\Qt6Gui.dll") $buildDir -Force
  Copy-Item (Join-Path $qtRoot "bin\Qt6Widgets.dll") $buildDir -Force
  New-Item -ItemType Directory -Force -Path (Join-Path $buildDir "platforms") | Out-Null
  Copy-Item (Join-Path $qtRoot "plugins\platforms\qwindows.dll") (Join-Path $buildDir "platforms") -Force
  Set-Content -Path (Join-Path $buildDir "qt.conf") -Encoding ASCII -Value "[Paths]`r`nPlugins = ."
}
Copy-Item (Join-Path $buildDir "LiveSub.exe") (Join-Path $payloadDir "app") -Force
Get-ChildItem $buildDir -Filter "*.dll" | ForEach-Object { Copy-Item $_.FullName (Join-Path $payloadDir "app") -Force }
if (Test-Path (Join-Path $buildDir "platforms")) {
  Copy-Item (Join-Path $buildDir "platforms") (Join-Path $payloadDir "app") -Recurse -Force
}
if (Test-Path (Join-Path $buildDir "styles")) {
  Copy-Item (Join-Path $buildDir "styles") (Join-Path $payloadDir "app") -Recurse -Force
}
if (Test-Path (Join-Path $buildDir "imageformats")) {
  Copy-Item (Join-Path $buildDir "imageformats") (Join-Path $payloadDir "app") -Recurse -Force
}
if (Test-Path (Join-Path $buildDir "qt.conf")) {
  Copy-Item (Join-Path $buildDir "qt.conf") (Join-Path $payloadDir "app") -Force
}
Copy-Item (Join-Path $buildDir "libc++.dll") (Join-Path $payloadDir "app") -Force
Copy-Item (Join-Path $buildDir "libunwind.dll") (Join-Path $payloadDir "app") -Force
if (Test-Path (Join-Path $buildDir "LiveSub.ico")) {
  Copy-Item (Join-Path $buildDir "LiveSub.ico") (Join-Path $payloadDir "app") -Force
}
if (Test-Path (Join-Path $buildDir "providers")) {
  Copy-Item (Join-Path $buildDir "providers") (Join-Path $payloadDir "app") -Recurse -Force
}
Set-Content -Path (Join-Path $payloadDir "app\Start-LiveSub.cmd") -Encoding ASCII -Value "@echo off`r`nstart `"`" `"%~dp0LiveSub.exe`"`r`n"
Copy-Item (Join-Path $root "extension") $payloadDir -Recurse -Force
Copy-Item (Join-Path $root "locales") $payloadDir -Recurse -Force
if (Test-Path (Join-Path $buildDir "locales")) {
  Copy-Item (Join-Path $buildDir "locales") (Join-Path $payloadDir "app") -Recurse -Force
}
Copy-Item (Join-Path $root "helpers\OpenModeWorker.py") (Join-Path $payloadDir "helpers") -Force
Copy-Item (Join-Path $root "helpers\OpenModePipeline.py") (Join-Path $payloadDir "helpers") -Force
Copy-Item (Join-Path $root "helpers\OpenModeDict.json") (Join-Path $payloadDir "helpers") -Force
Copy-Item (Join-Path $root "VERSION") $payloadDir -Force
Copy-Item (Join-Path $root "docs\*") (Join-Path $payloadDir "docs") -Recurse -Force
Copy-Item (Join-Path $PSScriptRoot "setup-livesub.ps1") (Join-Path $stageDir "setup-livesub.ps1") -Force

$archive = Join-Path $distDir "LiveSub-$version-Setup.7z"
if (Test-Path $archive) { Remove-Item $archive -Force }
& "C:\Program Files\7-Zip\7z.exe" a -t7z -mx=9 $archive "$stageDir\*" | Out-Null
if ($LASTEXITCODE -ne 0) { throw "压缩安装包失败" }

$config = @"
;!@Install@!UTF-8!
Title="LiveSub $version Setup"
BeginPrompt="Install LiveSub $version?"
RunProgram="powershell.exe -NoProfile -ExecutionPolicy Bypass -File setup-livesub.ps1"
;!@InstallEnd@!
"@
$configPath = Join-Path $distDir "sfx-config.txt"
[IO.File]::WriteAllText($configPath, $config)

$setupExe = Join-Path $distDir $setupName
if (Test-Path $setupExe) { Remove-Item $setupExe -Force }
$sfx = "C:\Program Files\7-Zip\7z.sfx"
cmd /c "copy /b `"$sfx`" + `"$configPath`" + `"$archive`" `"$setupExe`"" | Out-Null
if (-not (Test-Path $setupExe)) { throw "生成安装包失败" }

$sizeMb = [Math]::Round((Get-Item $setupExe).Length / 1MB, 2)
Write-Output "已生成 $setupExe"
Write-Output "安装包大小 ${sizeMb} MB"
