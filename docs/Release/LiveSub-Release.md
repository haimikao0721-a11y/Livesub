# Release/LiveSub-Release

本文说明 LiveSub beta 0.0.1 发布内容。文档先中文后英文。

## 中文

### tag1: 版本
- tag1: 版本号是 `0.0.1-beta`
- tag2: Git 标签是 `v0.0.1-beta`
- tag3: 这是测试版，用于本地安装和功能确认
- tag4: 安装包名称是 `LiveSub-0.0.1-beta-Setup.exe`

### tag2: 发布文件夹
- tag1: `app/`：主程序、运行库和启动脚本
- tag2: `extension/`：浏览器插件
- tag3: `helpers/`：宽松模式轻量脚本和词典
- tag4: `docs/`：中英文说明文档
- tag5: `VERSION`：当前版本号

### tag3: 本版内容
- tag1: 本机服务、TUI 和浏览器插件
- tag2: 视频字幕、漫画翻译和网页文字替换
- tag3: 宽松模式的本地 OCR 与机器翻译
- tag4: 可选本地大模型接口
- tag5: 可选择安装位置和首选语言的轻量安装包

### tag4: 安装
- tag1: 下载 Release 中的 `LiveSub-0.0.1-beta-Setup.exe`
- tag2: 选择安装位置和首选语言
- tag3: 启动 `app/LiveSub.exe`
- tag4: 在浏览器加载安装目录中的 `extension/`

### tag5: 说明
- tag1: 安装包不包含 Python 模型、本地大模型和 PyTorch
- tag2: 本地宽松模式需要另行安装轻量 OCR 与翻译依赖
- tag3: 云端识别和翻译需要用户自己填写 API 密钥

## English

This document describes the LiveSub beta 0.0.1 release. Chinese comes first, then English.

### tag1: Version
- tag1: The version is `0.0.1-beta`
- tag2: The Git tag is `v0.0.1-beta`
- tag3: This is a beta for local install and feature checks
- tag4: The installer name is `LiveSub-0.0.1-beta-Setup.exe`

### tag2: Release folders
- tag1: `app/`: main program, runtime libraries, and start script
- tag2: `extension/`: browser extension
- tag3: `helpers/`: compact open-mode scripts and dictionary
- tag4: `docs/`: bilingual documentation
- tag5: `VERSION`: current version

### tag3: What this build includes
- tag1: Local service, TUI, and browser extension
- tag2: Video subtitles, manga translation, and page text replacement
- tag3: Open-mode local OCR and machine translation
- tag4: Optional local large-model API
- tag5: Lightweight installer with install location and preferred language

### tag4: Install
- tag1: Download `LiveSub-0.0.1-beta-Setup.exe` from the Release
- tag2: Choose the install location and preferred language
- tag3: Start `app/LiveSub.exe`
- tag4: Load `extension/` from the install folder in the browser

### tag5: Notes
- tag1: The installer does not bundle Python models, a local large model, or PyTorch
- tag2: Local open mode needs the compact OCR and translation dependencies installed separately
- tag3: Cloud recognition and translation need the user's own API keys
