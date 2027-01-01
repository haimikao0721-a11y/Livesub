# Installer/LiveSub-Installer

本文说明 LiveSub 轻量安装包。文档先中文后英文。

## 中文

### tag1: 目标
- tag1: 安装包尽量轻量，不打包 Python 模型、本地大模型和 PyTorch
- tag5: 安装时会把主程序、Qt 运行库和界面插件一起放到 `app/`
- tag2: 安装时可以选择安装位置
- tag3: 安装时可以选择首选语言：中文、英语、日语、韩语、西班牙语、法语、德语、俄语
- tag4: 首选语言会写入 `uiLang`，并作为默认目标语言
- tag6: 装到已经安装过的位置时，会换成安装包里的程序文件，并保留本机设置、密钥和缓存

### tag2: 生成
- tag1: 先运行 `scripts/build.ps1`
- tag2: 再运行 `scripts/build-installer.ps1`
- tag3: 生成文件是 `dist/LiveSub-0.0.2-beta-Setup.exe`

### tag3: 安装内容
- tag1: `app/`：主程序、运行库、界面插件和启动脚本
- tag2: `extension/`：浏览器插件
- tag3: `helpers/`：轻量宽松模式脚本和词典
- tag4: `docs/`：中英文说明文档
- tag5: 开始菜单和桌面快捷方式，并使用 LiveSub 图标

### tag4: 使用
- tag1: 运行安装包，选择位置和语言
- tag2: 启动安装目录中的 `app/LiveSub.exe`
- tag3: 在浏览器加载安装目录中的 `extension/`
- tag4: 静默安装可用 `setup-livesub.ps1 -Silent -InstallDir <path> -UiLang zh`
- tag5: 再次安装到同一位置时，先关掉该位置正在运行的 LiveSub，再替换 `app/`、`extension/`、`helpers/`、`docs/` 和 `locales/`
- tag6: `%APPDATA%\LiveSub` 里的设置、密钥、令牌、缓存和自行插入的语言包会保留
- tag7: 更新时不会把已经选好的目标语言改回安装语言

## English

This document describes the lightweight LiveSub installer. Chinese comes first, then English.

### tag1: Goals
- tag1: Keep the package small and do not bundle Python models, a local large model, or PyTorch
- tag5: Install copies the main program, Qt runtime libraries, and interface plugins into `app/`
- tag2: The installer lets the user choose the install location
- tag3: The installer lets the user choose a preferred language: Chinese, English, Japanese, Korean, Spanish, French, German, or Russian
- tag4: The preferred language is saved as `uiLang` and used as the default target language
- tag6: Installing into a folder that already has LiveSub replaces the program files and keeps local settings, keys, and cache

### tag2: Build
- tag1: Run `scripts/build.ps1` first
- tag2: Then run `scripts/build-installer.ps1`
- tag3: The output file is `dist/LiveSub-0.0.2-beta-Setup.exe`

### tag3: Installed content
- tag1: `app/`: main program, runtime libraries, interface plugins, and start script
- tag2: The `extension/` browser extension
- tag3: Lightweight open-mode helpers and dictionary in `helpers/`
- tag4: `docs/`: bilingual documentation
- tag5: Start menu and desktop shortcuts that use the LiveSub icon

### tag4: Usage
- tag1: Run the installer, then choose location and language
- tag2: Start `app/LiveSub.exe` from the install folder
- tag3: Load `extension/` from the install folder in the browser
- tag4: Silent install can use `setup-livesub.ps1 -Silent -InstallDir <path> -UiLang zh`
- tag5: Installing again into the same folder closes LiveSub from that folder, then replaces `app/`, `extension/`, `helpers/`, `docs/`, and `locales/`
- tag6: Settings, keys, token, cache, and inserted language packs in `%APPDATA%\LiveSub` are kept
- tag7: An update does not change a target language that was already chosen back to the installer language
