# LiveSub

LiveSub 是一个本地优先的实时字幕与网页漫画翻译工具。它面向 Windows 上的 Chrome / Edge，用来处理本身没有字幕的视频，以及网页漫画。

## 能做什么

- 看视频时，在画面底部叠加透明字幕
- 看漫画时，把译文盖回原画面
- 目标语言支持中文、英语、日语
- 默认识别和翻译走 API，本地引擎可选
- 密钥只保存在本机中间层，插件和网页拿不到密钥
- 可用 SQLite 按网址和时间锚点缓存，重看时节省 token

## 结构

- `native/`：C++ 本机服务、TUI、缓存、服务商适配
- `extension/`：Chrome / Edge 插件，负责采集页面音视频画面并叠加字幕
- `demo/`：本地演示页
- `docs/运行复查链路/LiveSub-运行复查链路.md`：运行、报错、日志、复查的设计说明

## 命名规范

- 函数使用大驼峰，例如 `TranslateText`
- 变量使用小驼峰，例如 `targetLang`
- 常量使用全大写，例如 `MAX_LINES`
- 名字不以 `_` 开头

## 构建

需要 CMake 和 C++ 编译器。Windows 上可使用 LLVM-MinGW。

```powershell
powershell -File scripts/build.ps1
```

生成的程序是 `build/LiveSub.exe` 或 `build/native/LiveSub.exe`。

## 使用

1. 启动 `LiveSub.exe`，在 TUI 里选择是否开启缓存，并填写 API 密钥。
2. 打开 Chrome / Edge，加载 `extension/` 目录。
3. 在插件弹窗里填入本机端口和令牌。令牌位于 `%APPDATA%\LiveSub\token.txt`。
4. 打开视频或漫画页，按 `Alt+S` 或点击页面按钮开始。

未填写密钥时，程序会进入演示模式，方便先跑通流程。

## 许可

本项目使用 MITNC-1.1。详见 `LICENSE`。
