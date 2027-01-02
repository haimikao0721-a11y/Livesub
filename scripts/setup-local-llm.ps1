param(
  [string]$PullModel = ""
)

$ErrorActionPreference = "Stop"

Write-Output "本地大模型是可选项。LiveSub 默认不打包模型，也不安装 PyTorch。"
Write-Output "Local large models are optional. LiveSub does not bundle a model or install PyTorch."

$ollama = Get-Command ollama -ErrorAction SilentlyContinue
if (-not $ollama) {
  Write-Output "还没有检测到 Ollama。你可以自行安装后再运行本脚本。"
  Write-Output "安装说明: https://ollama.com/download"
  Write-Output "也可以改用其他兼容 OpenAI 接口的本机服务，默认地址是 http://127.0.0.1:11434/v1/chat/completions"
  exit 0
}

Write-Output "已检测到 Ollama: $($ollama.Source)"
try {
  $tags = Invoke-RestMethod -Uri "http://127.0.0.1:11434/api/tags" -Method Get
  if ($tags.models -and $tags.models.Count -gt 0) {
    Write-Output "当前本机模型:"
    foreach ($model in $tags.models) {
      Write-Output ("- " + $model.name)
    }
  } else {
    Write-Output "Ollama 已安装，但还没有模型。"
  }
} catch {
  Write-Output "Ollama 已安装，但本机服务还没有启动。请先运行 ollama serve。"
}

if ($PullModel) {
  Write-Output "开始下载可选模型: $PullModel"
  & ollama pull $PullModel
  if ($LASTEXITCODE -ne 0) {
    throw "模型下载没有完成。你可以稍后重试，或改用更小的模型。"
  }
  Write-Output "模型已准备好。可在 LiveSub 菜单 10 或插件弹窗里改用本地大模型。"
} else {
  Write-Output "如需下载模型，可执行: powershell -File scripts/setup-local-llm.ps1 -PullModel qwen2.5:3b"
  Write-Output "小模型更适合普通电脑。大模型只在机器带得动时再选。"
}
