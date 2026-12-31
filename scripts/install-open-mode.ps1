$ErrorActionPreference = "Stop"
python -m pip install rapidocr ctranslate2 sentencepiece pillow
$modelDir = Join-Path $env:APPDATA "LiveSub\models"
New-Item -ItemType Directory -Force -Path $modelDir | Out-Null
$packages = @(
  @{ Name = "ja_en"; Url = "https://data.argosopentech.com/argospm/v1/translate-ja_en-1_1.argosmodel" },
  @{ Name = "en_zh"; Url = "https://data.argosopentech.com/argospm/v1/translate-en_zh-1_9.argosmodel" }
)
foreach ($package in $packages) {
  $target = Join-Path $modelDir $package.Name
  $marker = Join-Path $target "sentencepiece.model"
  if (Test-Path $marker) {
    continue
  }
  $archive = Join-Path $env:TEMP ($package.Name + ".argosmodel")
  Invoke-WebRequest -Uri $package.Url -OutFile $archive
  $extractRoot = Join-Path $env:TEMP ($package.Name + "-extract")
  if (Test-Path $extractRoot) {
    Remove-Item $extractRoot -Recurse -Force
  }
  Expand-Archive -Path $archive -DestinationPath $extractRoot -Force
  $inner = Get-ChildItem $extractRoot | Select-Object -First 1
  New-Item -ItemType Directory -Force -Path $target | Out-Null
  Copy-Item (Join-Path $inner.FullName "metadata.json") $target -Force
  Copy-Item (Join-Path $inner.FullName "sentencepiece.model") $target -Force
  Copy-Item (Join-Path $inner.FullName "model") $target -Recurse -Force
}
Write-Output "宽松模式轻量依赖已安装。Open mode compact dependencies are installed."
Write-Output "默认只下载日译英和英译中模型。其他语言组合会在首次使用时再下载。"
