# Realtime Translation/LiveSub-Realtime Translation

## 中文

LiveSub 是一个本地优先的实时字幕与网页漫画翻译工具。它面向 Windows 上的 Chrome / Edge，用来处理本身没有字幕的视频，以及网页漫画。

### tag1: 能做什么
- tag1: 看视频时，在画面底部叠加透明字幕
- tag2: 看漫画时，把译文盖回原画面
- tag3: 目标语言和界面语言支持中文、英语、日语、韩语、西班牙语、法语、德语、俄语，并可插入其他语言包
- tag4: 默认识别和翻译走 API，本地引擎可选
- tag5: 密钥只保存在本机中间层，插件和网页拿不到密钥
- tag6: 可用 SQLite 按网址和时间锚点缓存，重看时节省 token

### tag2: 结构
- tag1: `native/src/app`：程序入口
- tag2: `native/src/core`：路径、设置、密钥、缓存、HTTP、JSON
- tag3: `native/src/engine`：字幕、漫画、翻译编排
- tag4: `native/src/providers`：演示、本地、云端服务商
- tag5: `native/src/openmode`：宽松模式
- tag6: `native/src/review`：运行复查日志
- tag7: `native/src/server`：本机中间层
- tag8: `native/src/ui`：TUI 和桌面界面
- tag9: `extension/`：按 background、content、popup、offscreen 拆分的浏览器插件
- tag10: `docs/ModuleLayout/LiveSub-ModuleLayout.md`：模块边界和文档索引
- tag11: `docs/EngineeringRules/LiveSub-EngineeringRules.md`：命名、文档和提交规范
- tag12: `docs/LocalModel/LiveSub-LocalModel.md`：可选本地大模型接口和准备说明
- tag13: `docs/Installer/LiveSub-Installer.md`：轻量安装包
- tag14: `docs/Release/LiveSub-Release.md`：beta 0.0.2 发布说明，含相对 0.0.1 更新了什么
- tag15: `docs/LanguagePacks/LiveSub-LanguagePacks.md`：语言包和可插入语言

### tag3: 命名规范
- tag1: 函数使用大驼峰，例如 `TranslateText`
- tag2: 变量使用小驼峰，例如 `targetLang`
- tag3: 常量使用全大写，例如 `MAX_LINES`
- tag4: 名字不以 `_` 开头

### tag4: 构建
需要 CMake 和 C++ 编译器。Windows 上可使用 LLVM-MinGW。

```powershell
powershell -File scripts/build.ps1
powershell -File scripts/build-installer.ps1
```

生成的程序是 `build/LiveSub.exe` 或 `build/native/LiveSub.exe`。安装包是 `dist/LiveSub-0.0.2-beta-Setup.exe`。

### tag5: 使用
- tag1: 启动 `LiveSub.exe`，在窗口里选择语言和引擎，并在云端模型服务里填写 API 密钥
- tag2: 打开 Chrome / Edge，加载 `extension/` 目录
- tag3: 在插件弹窗里填入本机端口和令牌。令牌位于 `%APPDATA%\LiveSub\token.txt`
- tag4: 打开视频或漫画页，按 `Alt+S` 或点击页面按钮开始

未填写密钥时，程序会进入演示模式，方便先跑通流程。

### tag6: 贡献与许可
- tag1: 欢迎按 `CONTRIBUTING.md` 参与贡献
- tag2: 本项目使用 MITNC-1.1，详见 `LICENSE`

## English

LiveSub is a local-first tool for live video subtitles and web manga translation. It targets Chrome / Edge on Windows, for videos that have no subtitles and for web comics.

### tag1: What it does
- tag1: Overlay transparent subtitles at the bottom of a video
- tag2: Cover manga text with the translation
- tag3: Target and interface languages include Chinese, English, Japanese, Korean, Spanish, French, German, and Russian, and extra language packs can be inserted
- tag4: Recognition and translation use APIs by default, with optional local engines
- tag5: API keys stay in the local middle layer and are not exposed to the extension or web pages
- tag6: SQLite can cache by URL and time anchor to save tokens on rewatch

### tag2: Layout
- tag1: `native/src/app`: program entry
- tag2: `native/src/core`: paths, settings, keys, cache, HTTP, and JSON
- tag3: `native/src/engine`: subtitle, manga, and translation orchestration
- tag4: `native/src/providers`: demo, local, and cloud providers
- tag5: `native/src/openmode`: open mode
- tag6: `native/src/review`: review logs
- tag7: `native/src/server`: local middle layer
- tag8: `native/src/ui`: TUI and desktop UI
- tag9: `extension/`: browser extension split into background, content, popup, and offscreen
- tag10: `docs/ModuleLayout/LiveSub-ModuleLayout.md`: module boundaries and doc index
- tag11: `docs/EngineeringRules/LiveSub-EngineeringRules.md`: naming, docs, and submit rules
- tag12: `docs/LocalModel/LiveSub-LocalModel.md`: optional local large-model API and setup notes
- tag13: `docs/Installer/LiveSub-Installer.md`: lightweight installer
- tag14: `docs/Release/LiveSub-Release.md`: beta 0.0.2 release notes, including what changed since 0.0.1
- tag15: `docs/LanguagePacks/LiveSub-LanguagePacks.md`: language packs and insertable languages

### tag3: Naming rules
- tag1: Functions use PascalCase, for example `TranslateText`
- tag2: Variables use camelCase, for example `targetLang`
- tag3: Constants use UPPER_CASE, for example `MAX_LINES`
- tag4: Names must not start with `_`

### tag4: Build
CMake and a C++ compiler are required. On Windows, LLVM-MinGW can be used.

```powershell
powershell -File scripts/build.ps1
powershell -File scripts/build-installer.ps1
```

The output is `build/LiveSub.exe` or `build/native/LiveSub.exe`. The installer is `dist/LiveSub-0.0.2-beta-Setup.exe`.

### tag5: Usage
- tag1: Start `LiveSub.exe`, choose language and engine in the window, and fill in API keys under cloud model services
- tag2: Open Chrome / Edge and load the `extension/` directory
- tag3: Enter the local port and token in the extension popup. The token is in `%APPDATA%\LiveSub\token.txt`
- tag4: Open a video or manga page, then press `Alt+S` or click the page button

If no API key is set, the app uses demo mode so the flow can be tried first.

### tag6: Contributing and license
- tag1: Contributions are welcome under `CONTRIBUTING.md`
- tag2: This project uses MITNC-1.1. See `LICENSE`
