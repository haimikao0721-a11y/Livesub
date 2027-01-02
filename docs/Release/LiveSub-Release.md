# Release/LiveSub-Release

本文说明 LiveSub beta 0.0.2 发布内容，以及相对 beta 0.0.1 更新了什么。文档先中文后英文。

## 中文

### tag1: 版本
- tag1: 版本号是 `0.0.2-beta`
- tag2: Git 标签是 `v0.0.2-beta`
- tag3: 这是测试版，用于本地安装和功能确认
- tag4: 安装包名称是 `LiveSub-0.0.2-beta-Setup.exe`
- tag5: 上一版说明仍保留在 `docs/Release/LiveSub-ReleaseNotes-0.0.1-beta.md`

### tag2: 发布文件夹
- tag1: `app/`：主程序、运行库、界面插件和启动脚本
- tag2: `extension/`：浏览器插件
- tag3: `helpers/`：宽松模式轻量脚本和词典
- tag4: `docs/`：中英文说明文档，含本版更新说明
- tag5: `locales/`：内置语言包
- tag6: `VERSION`：当前版本号

### tag3: 相对 0.0.1 更新了什么
- tag1: 桌面改成 Qt 窗口，侧栏可以折叠，滚动条改成刻度方式
- tag2: 内置八种常用语言，并可以插入其他语言包
- tag3: 侧栏不再重复显示程序图标和 LiveSub 标题
- tag4: 网页文字替换后会继续替换新出现的文字，关闭实时翻译不会还原已替换文字
- tag5: 插件弹窗重新分组，恢复网页文字后会提示已经恢复
- tag6: 运行复查可以按运行编号核对，空音频和空图片不再生成演示结果
- tag7: 再次安装到同一位置时，会换成新的程序文件，并保留设置、密钥、令牌和缓存
- tag8: 详细条目见 `docs/Release/LiveSub-ReleaseNotes-0.0.2-beta.md`

### tag4: 本版仍包含
- tag1: 本机服务、桌面窗口和浏览器插件
- tag2: 视频字幕、漫画翻译和网页文字替换
- tag3: 宽松模式的本地 OCR 与机器翻译
- tag4: 可选本地大模型接口
- tag5: 可选择安装位置和首选语言的轻量安装包

### tag5: 安装
- tag1: 下载 Release 中的 `LiveSub-0.0.2-beta-Setup.exe`
- tag2: 选择安装位置和首选语言
- tag3: 启动 `app/LiveSub.exe`
- tag4: 在浏览器加载安装目录中的 `extension/`
- tag5: 如果浏览器里还装着旧插件，重新加载安装目录中的 `extension/`

### tag6: 说明
- tag1: 安装包不包含 Python 模型、本地大模型和 PyTorch
- tag2: 本地宽松模式需要另行安装轻量 OCR 与翻译依赖
- tag3: 云端识别和翻译需要用户自己填写 API 密钥

## English

This document describes the LiveSub beta 0.0.2 release and what changed since beta 0.0.1. Chinese comes first, then English.

### tag1: Version
- tag1: The version is `0.0.2-beta`
- tag2: The Git tag is `v0.0.2-beta`
- tag3: This is a beta for local install and feature checks
- tag4: The installer name is `LiveSub-0.0.2-beta-Setup.exe`
- tag5: The previous notes remain in `docs/Release/LiveSub-ReleaseNotes-0.0.1-beta.md`

### tag2: Release folders
- tag1: `app/`: main program, runtime libraries, interface plugins, and start script
- tag2: `extension/`: browser extension
- tag3: `helpers/`: compact open-mode scripts and dictionary
- tag4: `docs/`: bilingual documentation, including this build's change notes
- tag5: `locales/`: built-in language packs
- tag6: `VERSION`: current version

### tag3: What changed since 0.0.1
- tag1: The desktop app is now a Qt window with a collapsible sidebar and a tick-style scrollbar
- tag2: Eight common languages are built in, and other language packs can be inserted
- tag3: The sidebar no longer repeats the app icon or the LiveSub title
- tag4: Page text replacement keeps translating newly appearing text, and turning live translation off does not restore replaced text
- tag5: The extension popup is regrouped, and restore now reports that page text was restored
- tag6: Run review can follow a run id, and empty audio or images no longer create demo results
- tag7: Installing again into the same folder replaces the program files and keeps settings, keys, token, and cache
- tag8: The full list is in `docs/Release/LiveSub-ReleaseNotes-0.0.2-beta.md`

### tag4: This build still includes
- tag1: Local service, desktop window, and browser extension
- tag2: Video subtitles, manga translation, and page text replacement
- tag3: Open-mode local OCR and machine translation
- tag4: Optional local large-model API
- tag5: Lightweight installer with install location and preferred language

### tag5: Install
- tag1: Download `LiveSub-0.0.2-beta-Setup.exe` from the Release
- tag2: Choose the install location and preferred language
- tag3: Start `app/LiveSub.exe`
- tag4: Load `extension/` from the install folder in the browser
- tag5: If an older extension is already loaded, reload `extension/` from the install folder

### tag6: Notes
- tag1: The installer does not bundle Python models, a local large model, or PyTorch
- tag2: Local open mode needs the compact OCR and translation dependencies installed separately
- tag3: Cloud recognition and translation need the user's own API keys
