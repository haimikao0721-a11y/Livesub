param(
  [string]$InstallDir = "",
  [ValidateSet("zh", "en", "ja", "")]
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

function Get-Text([string]$lang, [string]$key) {
  $table = @{
    zh = @{
      title = "LiveSub 安装"
      dir = "安装位置"
      browse = "浏览"
      lang = "首选语言"
      install = "安装"
      cancel = "取消"
      done = "安装完成。可以启动 LiveSub，再加载 extension 目录。"
      missing = "安装包内容不完整。"
    }
    en = @{
      title = "LiveSub Setup"
      dir = "Install location"
      browse = "Browse"
      lang = "Preferred language"
      install = "Install"
      cancel = "Cancel"
      done = "Installation finished. Start LiveSub, then load the extension folder."
      missing = "The installer payload is incomplete."
    }
    ja = @{
      title = "LiveSub セットアップ"
      dir = "インストール先"
      browse = "参照"
      lang = "優先言語"
      install = "インストール"
      cancel = "キャンセル"
      done = "インストールが完了しました。LiveSub を起動し、extension フォルダーを読み込んでください。"
      missing = "インストーラーの内容が不完全です。"
    }
  }
  if (-not $table.ContainsKey($lang)) { $lang = "zh" }
  return $table[$lang][$key]
}

function Save-InstallSettings([string]$lang) {
  $dataDir = Join-Path $env:APPDATA "LiveSub"
  New-Item -ItemType Directory -Force -Path $dataDir | Out-Null
  $settingsPath = Join-Path $dataDir "settings.json"
  $settings = [ordered]@{}
  if (Test-Path $settingsPath) {
    $loaded = Get-Content $settingsPath -Raw -Encoding UTF8 | ConvertFrom-Json
    $loaded.PSObject.Properties | ForEach-Object { $settings[$_.Name] = $_.Value }
  }
  $settings["uiLang"] = $lang
  $settings["targetLang"] = $lang
  ($settings | ConvertTo-Json -Depth 6) | Set-Content -Path $settingsPath -Encoding UTF8
}

function Install-LiveSub([string]$targetDir, [string]$lang) {
  $appSource = Get-AppSource $payloadRoot
  if (-not (Test-Path (Join-Path $appSource "LiveSub.exe"))) {
    throw (Get-Text $lang "missing")
  }
  $appDir = Join-Path $targetDir "app"
  New-Item -ItemType Directory -Force -Path $appDir | Out-Null
  Copy-Item (Join-Path $appSource "LiveSub.exe") $appDir -Force
  Copy-Item (Join-Path $appSource "libc++.dll") $appDir -Force
  Copy-Item (Join-Path $appSource "libunwind.dll") $appDir -Force
  Copy-Item (Join-Path $appSource "Start-LiveSub.cmd") $appDir -Force
  if (Test-Path (Join-Path $appSource "LiveSub.ico")) {
    Copy-Item (Join-Path $appSource "LiveSub.ico") $appDir -Force
  }
  Copy-Item (Join-Path $payloadRoot "extension") $targetDir -Recurse -Force
  Copy-Item (Join-Path $payloadRoot "helpers") $targetDir -Recurse -Force
  if (Test-Path (Join-Path $payloadRoot "docs")) {
    Copy-Item (Join-Path $payloadRoot "docs") $targetDir -Recurse -Force
  }
  if (Test-Path (Join-Path $payloadRoot "VERSION")) {
    Copy-Item (Join-Path $payloadRoot "VERSION") $targetDir -Force
  }
  Save-InstallSettings $lang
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
  Set-Content -Path (Join-Path $targetDir "install.json") -Encoding UTF8 -Value (@{
    installDir = $targetDir
    uiLang = $lang
    version = "0.0.1-beta"
  } | ConvertTo-Json)
}

if (-not $InstallDir) {
  $InstallDir = Join-Path $env:LOCALAPPDATA "LiveSub"
}
if (-not $UiLang) {
  $UiLang = "zh"
}

if ($Silent) {
  Install-LiveSub $InstallDir $UiLang
  Write-Output (Get-Text $UiLang "done")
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
[void]$langBox.Items.Add("中文")
[void]$langBox.Items.Add("English")
[void]$langBox.Items.Add("日本語")
$langBox.SelectedIndex = 0
$langBox.Add_SelectedIndexChanged({
  $selected = @("zh", "en", "ja")[$langBox.SelectedIndex]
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
  $selected = @("zh", "en", "ja")[$langBox.SelectedIndex]
  try {
    Install-LiveSub $dirBox.Text $selected
    [System.Windows.Forms.MessageBox]::Show((Get-Text $selected "done"), (Get-Text $selected "title"))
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
