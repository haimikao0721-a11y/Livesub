param(
  [string]$AppDir = ""
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
if (-not $AppDir) {
  $AppDir = Join-Path $root "build\native"
}
$exePath = Join-Path $AppDir "LiveSub.exe"
$iconPath = Join-Path $AppDir "LiveSub.ico"
if (-not (Test-Path $exePath)) {
  throw "LiveSub.exe was not found."
}

$shell = New-Object -ComObject WScript.Shell
$shortcutTargets = @(
  (Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\LiveSub.lnk"),
  (Join-Path ([Environment]::GetFolderPath("Desktop")) "LiveSub.lnk")
)
foreach ($shortcutPath in $shortcutTargets) {
  $shortcut = $shell.CreateShortcut($shortcutPath)
  $shortcut.TargetPath = $exePath
  $shortcut.WorkingDirectory = $AppDir
  $shortcut.WindowStyle = 1
  $shortcut.Description = "LiveSub"
  if (Test-Path $iconPath) {
    $shortcut.IconLocation = "$iconPath,0"
  } else {
    $shortcut.IconLocation = "$exePath,0"
  }
  $shortcut.Save()
  Write-Output $shortcutPath
}
