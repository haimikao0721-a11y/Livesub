# 实时字幕翻译/LiveSub-实时字幕翻译

## 中文

LiveSub 是一个本地优先的实时字幕与网页漫画翻译工具。它面向 Windows 上的 Chrome / Edge，用来处理本身没有字幕的视频，以及网页漫画。

### tag1: 能做什么
- tag1: 看视频时，在画面底部叠加透明字幕
- tag2: 看漫画时，把译文盖回原画面
- tag3: 目标语言支持中文、英语、日语
- tag4: 默认识别和翻译走 API，本地引擎可选
- tag5: 密钥只保存在本机中间层，插件和网页拿不到密钥
- tag6: 可用 SQLite 按网址和时间锚点缓存，重看时节省 token

### tag2: 结构
- tag1: `native/`：C++ 本机服务、TUI、缓存、服务商适配
- tag2: `extension/`：Chrome / Edge 插件，负责采集页面音视频画面并叠加字幕
- tag3: `demo/`：本地演示页
- tag4: `CONTRIBUTING.md`：贡献规范
- tag5: `docs/运行复查链路/LiveSub-运行复查链路.md`：运行、报错、日志、复查的说明。日志在 `%APPDATA%\LiveSub\logs\`，TUI 菜单 7 可按运行编号复查
- tag6: `docs/宽松模式/LiveSub-宽松模式.md`：可关可开的宽松模式。打开后只使用 OCR 和机器翻译

### tag3: 命名规范
- tag1: 函数使用大驼峰，例如 `TranslateText`
- tag2: 变量使用小驼峰，例如 `targetLang`
- tag3: 常量使用全大写，例如 `MAX_LINES`
- tag4: 名字不以 `_` 开头

### tag4: 构建
需要 CMake 和 C++ 编译器。Windows 上可使用 LLVM-MinGW。

```powershell
powershell -File scripts/build.ps1
```

生成的程序是 `build/LiveSub.exe` 或 `build/native/LiveSub.exe`。

### tag5: 使用
- tag1: 启动 `LiveSub.exe`，在 TUI 里选择是否开启缓存，并填写 API 密钥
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
- tag3: Target languages include Chinese, English, and Japanese
- tag4: Recognition and translation use APIs by default, with optional local engines
- tag5: API keys stay in the local middle layer and are not exposed to the extension or web pages
- tag6: SQLite can cache by URL and time anchor to save tokens on rewatch

### tag2: Layout
- tag1: `native/`: C++ local service, TUI, cache, and provider adapters
- tag2: `extension/`: Chrome / Edge extension that captures page media and draws overlays
- tag3: `demo/`: local demo page
- tag4: `CONTRIBUTING.md`: contribution rules
- tag5: `docs/运行复查链路/LiveSub-运行复查链路.md`: notes for run, error, log, and review. Logs live in `%APPDATA%\LiveSub\logs\`, and TUI menu 7 can review by run id
- tag6: `docs/宽松模式/LiveSub-宽松模式.md`: optional open mode. When it is on, only OCR and machine translation are used

### tag3: Naming rules
- tag1: Functions use PascalCase, for example `TranslateText`
- tag2: Variables use camelCase, for example `targetLang`
- tag3: Constants use UPPER_CASE, for example `MAX_LINES`
- tag4: Names must not start with `_`

### tag4: Build
CMake and a C++ compiler are required. On Windows, LLVM-MinGW can be used.

```powershell
powershell -File scripts/build.ps1
```

The output is `build/LiveSub.exe` or `build/native/LiveSub.exe`.

### tag5: Usage
- tag1: Start `LiveSub.exe`, choose whether to enable cache in the TUI, and fill in API keys
- tag2: Open Chrome / Edge and load the `extension/` directory
- tag3: Enter the local port and token in the extension popup. The token is in `%APPDATA%\LiveSub\token.txt`
- tag4: Open a video or manga page, then press `Alt+S` or click the page button

If no API key is set, the app uses demo mode so the flow can be tried first.

### tag6: Contributing and license
- tag1: Contributions are welcome under `CONTRIBUTING.md`
- tag2: This project uses MITNC-1.1. See `LICENSE`
