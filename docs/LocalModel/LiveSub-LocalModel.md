# Local Model/LiveSub-Local Model

本文说明可选的本地大模型。文档先中文后英文。

## 中文

### tag1: 定位
- tag1: 本地大模型不是必选项，默认不安装
- tag2: 电脑带得动时，用户可以自己选择启用
- tag3: LiveSub 不打包大模型，也不为此安装 PyTorch
- tag4: 低配电脑继续使用云端接口，或宽松模式的轻量 OCR 与机器翻译

### tag2: 接口
- tag1: 默认对接本机 OpenAI 兼容接口 `http://127.0.0.1:11434/v1/chat/completions`
- tag2: 设置字段为 `localLlmUrl` 和 `localLlmModel`
- tag3: 引擎选择 `local` 后，翻译和漫画看图走这个本机接口
- tag4: `/v1/bootstrap` 会返回本地大模型是否可用

### tag3: 准备内容
- tag1: 先安装本机模型服务，例如 Ollama
- tag2: 再按机器能力选择模型，普通电脑优先小模型
- tag3: 可用 `scripts/setup-local-llm.ps1` 检查接口和已装模型
- tag4: 只有显式传入 `-PullModel` 时，脚本才会下载模型

### tag4: 选择入口
- tag1: TUI 菜单 10 可以查看状态并改用本地大模型
- tag2: 插件弹窗可以选择本地大模型
- tag3: 未检测到本机服务时，引擎保持原选择
- tag4: 宽松模式开启后，仍只走 OCR 和机器翻译

## English

This document describes the optional local large model. Chinese comes first, then English.

### tag1: Role
- tag1: A local large model is optional and is not installed by default
- tag2: Users can enable it only when the computer can run it
- tag3: LiveSub does not bundle a large model and does not install PyTorch for this path
- tag4: Lower-end computers can keep using cloud APIs, or open-mode compact OCR and machine translation

### tag2: Interface
- tag1: The default target is the local OpenAI-compatible API `http://127.0.0.1:11434/v1/chat/completions`
- tag2: The setting fields are `localLlmUrl` and `localLlmModel`
- tag3: After the engine is set to `local`, translation and manga vision use this local API
- tag4: `/v1/bootstrap` reports whether a local large model is available

### tag3: Setup
- tag1: Install a local model service first, for example Ollama
- tag2: Then choose a model that fits the machine; ordinary computers should start with a small model
- tag3: `scripts/setup-local-llm.ps1` can check the API and installed models
- tag4: The script downloads a model only when `-PullModel` is passed explicitly

### tag4: Choice
- tag1: TUI menu 10 can show status and switch to the local large model
- tag2: The extension popup can choose the local large model
- tag3: If no local service is detected, the current engine stays unchanged
- tag4: When open mode is on, the flow still uses only OCR and machine translation
