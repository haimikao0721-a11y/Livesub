param(
  [string]$InstallDir = "",
  [ValidateSet("zh", "en", "ja", "ko", "es", "fr", "de", "ru", "")]
  [string]$UiLang = "",
  [switch]$Silent
)

$ErrorActionPreference = "Stop"
$payloadRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
if (Test-Path (Join-Path $payloadRoot "payload\app\LiveSub.exe")) {
  $payloadRoot = Join-Path $payloadRoot "payload"
} elseif (-not (Test-Path (Join-Path $payloadRoot "app\LiveSub.exe")) -and -not (Test-Path (Join-Path $payloadRoot "LiveSub.exe"))) {
  $payloadRoot = Join-Path $payloadRoot "payload"
}

function Get-AppSource([string]$root) {
  $organized = Join-Path $root "app\LiveSub.exe"
  if (Test-Path $organized) {
    return (Join-Path $root "app")
  }
  return $root
}

function Get-LocalePack([string]$lang) {
  $candidates = @(
    (Join-Path $payloadRoot "locales\$lang.json"),
    (Join-Path $payloadRoot "app\locales\$lang.json"),
    (Join-Path (Split-Path -Parent $PSScriptRoot) "locales\$lang.json")
  )
  foreach ($path in $candidates) {
    if (Test-Path $path) {
      return (Get-Content $path -Raw -Encoding UTF8 | ConvertFrom-Json)
    }
  }
  return $null
}

function Get-Text([string]$lang, [string]$key) {
  $map = @{
    title = "installTitle"
    dir = "installDir"
    browse = "browse"
    lang = "preferredLang"
    install = "install"
    cancel = "cancel"
    done = "installDone"
    updated = "installUpdated"
    missing = "payloadMissing"
    closeFailed = "installCloseFailed"
  }
  $pack = Get-LocalePack $lang
  if (-not $pack) { $pack = Get-LocalePack "zh" }
  if ($pack -and $pack.strings) {
    $stringKey = $map[$key]
    $value = $pack.strings.$stringKey
    if ($value) { return [string]$value }
  }
  return $key
}

function Get-LangChoices() {
  $codes = @("zh", "en", "ja", "ko", "es", "fr", "de", "ru")
  $names = @()
  foreach ($code in $codes) {
    $pack = Get-LocalePack $code
    if ($pack -and $pack.name) {
      $names += [string]$pack.name
    } else {
      $names += $code
    }
  }
  $localeDirs = @(
    (Join-Path $payloadRoot "locales"),
    (Join-Path $env:APPDATA "LiveSub\locales")
  )
  foreach ($dir in $localeDirs) {
    if (-not (Test-Path $dir)) { continue }
    Get-ChildItem $dir -Filter "*.json" | ForEach-Object {
      $code = [IO.Path]::GetFileNameWithoutExtension($_.Name)
      if ($codes -notcontains $code) {
        $codes += $code
        try {
          $pack = Get-Content $_.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
          $names += $(if ($pack.name) { [string]$pack.name } else { $code })
        } catch {
          $names += $code
        }
      }
    }
  }
  return @{ codes = $codes; names = $names }
}

function Get-SavedInstallDir() {
  $pointer = Join-Path $env:APPDATA "LiveSub\install.json"
  if (Test-Path $pointer) {
    try {
      $saved = Get-Content $pointer -Raw -Encoding UTF8 | ConvertFrom-Json
      if ($saved.installDir) {
        return [string]$saved.installDir
      }
    } catch {
    }
  }
  $defaultDir = Join-Path $env:LOCALAPPDATA "LiveSub"
  if (Test-Path (Join-Path $defaultDir "install.json")) {
    return $defaultDir
  }
  return ""
}

function Get-SavedUiLang() {
  $settingsPath = Join-Path $env:APPDATA "LiveSub\settings.json"
  if (-not (Test-Path $settingsPath)) {
    return ""
  }
  try {
    $settings = Get-Content $settingsPath -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($settings.uiLang) {
      return [string]$settings.uiLang
    }
  } catch {
  }
  return ""
}

function Test-ExistingInstall([string]$targetDir) {
  return (Test-Path (Join-Path $targetDir "install.json")) -or (Test-Path (Join-Path $targetDir "app\LiveSub.exe"))
}

function Stop-InstalledLiveSub([string]$targetDir, [string]$lang) {
  $exe = Join-Path $targetDir "app\LiveSub.exe"
  if (-not (Test-Path $exe)) {
    return
  }
  $full = [IO.Path]::GetFullPath($exe)
  Get-CimInstance Win32_Process -Filter "Name = 'LiveSub.exe'" | ForEach-Object {
    if (-not $_.ExecutablePath) {
      return
    }
    if ([IO.Path]::GetFullPath($_.ExecutablePath) -eq $full) {
      Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue
    }
  }
  Start-Sleep -Milliseconds 600
  $stillRunning = Get-CimInstance Win32_Process -Filter "Name = 'LiveSub.exe'" | Where-Object {
    $_.ExecutablePath -and ([IO.Path]::GetFullPath($_.ExecutablePath) -eq $full)
  }
  if ($stillRunning) {
    throw (Get-Text $lang "closeFailed")
  }
}

function Remove-InstalledProgram([string]$targetDir) {
  foreach ($name in @("app", "extension", "helpers", "docs", "locales")) {
    $path = Join-Path $targetDir $name
    if (Test-Path $path) {
      Remove-Item $path -Recurse -Force
    }
  }
}

function Save-InstallSettings([string]$lang, [bool]$upgrade) {
  $dataDir = Join-Path $env:APPDATA "LiveSub"
  New-Item -ItemType Directory -Force -Path $dataDir | Out-Null
  $settingsPath = Join-Path $dataDir "settings.json"
  $settings = [ordered]@{}
  if (Test-Path $settingsPath) {
    $loaded = Get-Content $settingsPath -Raw -Encoding UTF8 | ConvertFrom-Json
    $loaded.PSObject.Properties | ForEach-Object { $settings[$_.Name] = $_.Value }
  }
  if (-not $upgrade) {
    $settings["uiLang"] = $lang
    $settings["targetLang"] = $lang
  } elseif ($lang) {
    $settings["uiLang"] = $lang
  }
  ($settings | ConvertTo-Json -Depth 6) | Set-Content -Path $settingsPath -Encoding UTF8
}

function Install-LiveSub([string]$targetDir, [string]$lang) {
  $appSource = Get-AppSource $payloadRoot
  if (-not (Test-Path (Join-Path $appSource "LiveSub.exe"))) {
    throw (Get-Text $lang "missing")
  }
  $upgrade = Test-ExistingInstall $targetDir
  if ($upgrade) {
    Stop-InstalledLiveSub $targetDir $lang
    Remove-InstalledProgram $targetDir
  }
  $appDir = Join-Path $targetDir "app"
  New-Item -ItemType Directory -Force -Path $appDir | Out-Null
  Copy-Item (Join-Path $appSource "*") $appDir -Recurse -Force
  Copy-Item (Join-Path $payloadRoot "extension") $targetDir -Recurse -Force
  if (Test-Path (Join-Path $payloadRoot "locales")) {
    Copy-Item (Join-Path $payloadRoot "locales") $targetDir -Recurse -Force
    Copy-Item (Join-Path $payloadRoot "locales") $appDir -Recurse -Force
  }
  Copy-Item (Join-Path $payloadRoot "helpers") $targetDir -Recurse -Force
  if (Test-Path (Join-Path $payloadRoot "docs")) {
    Copy-Item (Join-Path $payloadRoot "docs") $targetDir -Recurse -Force
  }
  if (Test-Path (Join-Path $payloadRoot "VERSION")) {
    Copy-Item (Join-Path $payloadRoot "VERSION") $targetDir -Force
  }
  Save-InstallSettings $lang $upgrade
  $shell = New-Object -ComObject WScript.Shell
  $iconPath = Join-Path $appDir "LiveSub.ico"
  $shortcutTargets = @(
    (Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\LiveSub.lnk"),
    (Join-Path ([Environment]::GetFolderPath("Desktop")) "LiveSub.lnk")
  )
  foreach ($shortcutPath in $shortcutTargets) {
    $shortcutDir = Split-Path -Parent $shortcutPath
    New-Item -ItemType Directory -Force -Path $shortcutDir | Out-Null
    $shortcut = $shell.CreateShortcut($shortcutPath)
    $shortcut.TargetPath = Join-Path $appDir "LiveSub.exe"
    $shortcut.WorkingDirectory = $appDir
    $shortcut.WindowStyle = 1
    $shortcut.Description = "LiveSub"
    if (Test-Path $iconPath) {
      $shortcut.IconLocation = "$iconPath,0"
    } else {
      $shortcut.IconLocation = "$(Join-Path $appDir 'LiveSub.exe'),0"
    }
    $shortcut.Save()
  }
  $version = "0.0.2-beta"
  $versionFile = Join-Path $payloadRoot "VERSION"
  if (Test-Path $versionFile) {
    $version = (Get-Content $versionFile -Raw).Trim()
  }
  $record = @{
    installDir = $targetDir
    uiLang = $lang
    version = $version
  } | ConvertTo-Json
  Set-Content -Path (Join-Path $targetDir "install.json") -Encoding UTF8 -Value $record
  $dataDir = Join-Path $env:APPDATA "LiveSub"
  New-Item -ItemType Directory -Force -Path $dataDir | Out-Null
  Set-Content -Path (Join-Path $dataDir "install.json") -Encoding UTF8 -Value $record
  return $upgrade
}

if (-not $InstallDir) {
  $savedDir = Get-SavedInstallDir
  if ($savedDir) {
    $InstallDir = $savedDir
  } else {
    $InstallDir = Join-Path $env:LOCALAPPDATA "LiveSub"
  }
}
if (-not $UiLang) {
  $savedLang = Get-SavedUiLang
  if ($savedLang) {
    $UiLang = $savedLang
  } else {
    $UiLang = "zh"
  }
}

if ($Silent) {
  $upgrade = Install-LiveSub $InstallDir $UiLang
  if ($upgrade) {
    Write-Output (Get-Text $UiLang "updated")
  } else {
    Write-Output (Get-Text $UiLang "done")
  }
  exit 0
}

Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[System.Windows.Forms.Application]::EnableVisualStyles()

$form = New-Object System.Windows.Forms.Form
$form.Text = Get-Text $UiLang "title"
$form.Width = 520
$form.Height = 240
$form.StartPosition = "CenterScreen"
$form.FormBorderStyle = "FixedDialog"
$form.MaximizeBox = $false

$dirLabel = New-Object System.Windows.Forms.Label
$dirLabel.Left = 16
$dirLabel.Top = 20
$dirLabel.Width = 120
$dirLabel.Text = Get-Text $UiLang "dir"
$form.Controls.Add($dirLabel)

$dirBox = New-Object System.Windows.Forms.TextBox
$dirBox.Left = 140
$dirBox.Top = 16
$dirBox.Width = 260
$dirBox.Text = $InstallDir
$form.Controls.Add($dirBox)

$browseBtn = New-Object System.Windows.Forms.Button
$browseBtn.Left = 410
$browseBtn.Top = 14
$browseBtn.Width = 70
$browseBtn.Text = Get-Text $UiLang "browse"
$browseBtn.Add_Click({
  $dialog = New-Object System.Windows.Forms.FolderBrowserDialog
  $dialog.SelectedPath = $dirBox.Text
  if ($dialog.ShowDialog() -eq "OK") {
    $dirBox.Text = $dialog.SelectedPath
  }
})
$form.Controls.Add($browseBtn)

$langLabel = New-Object System.Windows.Forms.Label
$langLabel.Left = 16
$langLabel.Top = 64
$langLabel.Width = 120
$langLabel.Text = Get-Text $UiLang "lang"
$form.Controls.Add($langLabel)

$langBox = New-Object System.Windows.Forms.ComboBox
$langBox.Left = 140
$langBox.Top = 60
$langBox.Width = 260
$langBox.DropDownStyle = "DropDownList"
$langChoices = Get-LangChoices
foreach ($name in $langChoices.names) {
  [void]$langBox.Items.Add($name)
}
$savedIndex = [array]::IndexOf($langChoices.codes, $UiLang)
if ($savedIndex -lt 0) { $savedIndex = 0 }
$langBox.SelectedIndex = $savedIndex
$langBox.Add_SelectedIndexChanged({
  $selected = $langChoices.codes[$langBox.SelectedIndex]
  $form.Text = Get-Text $selected "title"
  $dirLabel.Text = Get-Text $selected "dir"
  $browseBtn.Text = Get-Text $selected "browse"
  $langLabel.Text = Get-Text $selected "lang"
  $installBtn.Text = Get-Text $selected "install"
  $cancelBtn.Text = Get-Text $selected "cancel"
})
$form.Controls.Add($langBox)

$installBtn = New-Object System.Windows.Forms.Button
$installBtn.Left = 140
$installBtn.Top = 120
$installBtn.Width = 120
$installBtn.Text = Get-Text $UiLang "install"
$installBtn.Add_Click({
  $selected = $langChoices.codes[$langBox.SelectedIndex]
  try {
    $upgrade = Install-LiveSub $dirBox.Text $selected
    $doneKey = $(if ($upgrade) { "updated" } else { "done" })
    [System.Windows.Forms.MessageBox]::Show((Get-Text $selected $doneKey), (Get-Text $selected "title"))
    $form.Close()
  } catch {
    [System.Windows.Forms.MessageBox]::Show($_.Exception.Message, (Get-Text $selected "title"))
  }
})
$form.Controls.Add($installBtn)

$cancelBtn = New-Object System.Windows.Forms.Button
$cancelBtn.Left = 280
$cancelBtn.Top = 120
$cancelBtn.Width = 120
$cancelBtn.Text = Get-Text $UiLang "cancel"
$cancelBtn.Add_Click({ $form.Close() })
$form.Controls.Add($cancelBtn)

[void]$form.ShowDialog()
