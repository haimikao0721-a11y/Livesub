# Module Layout/LiveSub-Module Layout

本文说明 LiveSub 拆分后的模块边界。文档先中文后英文。

## 中文

### tag1: 目标
- tag1: 每个模块只负责一件事
- tag2: 目录按模块重组，方便查找和替换
- tag3: 文档和代码使用同一套模块名称
- tag4: 命名继续遵守大驼峰函数、小驼峰变量、全大写常量

### tag2: 本机模块
- tag1: `native/src/app`：程序入口
- tag2: `native/src/core`：路径、设置、密钥、缓存、HTTP、JSON
- tag3: `native/src/engine`：字幕、漫画、翻译编排
- tag4: `native/src/providers`：演示、本地、云端服务商
- tag5: `native/src/openmode`：宽松模式常驻轻量 OCR 与机器翻译
- tag6: `native/src/review`：运行编号和本机日志
- tag7: `native/src/server`：本机中间层接口
- tag8: `native/src/ui`：TUI、采集和桌面叠加

### tag3: 插件模块
- tag1: `extension/background`：本机服务通信和采集控制
- tag2: `extension/content`：字幕叠加、漫画覆盖和网页文字替换
- tag3: `extension/popup`：连接、语言和宽松模式开关
- tag4: `extension/offscreen`：页内音频采集

### tag4: 文档模块
- tag1: `docs/ModuleLayout/LiveSub-ModuleLayout.md`
- tag2: `docs/LocalService/LiveSub-LocalService.md`
- tag3: `docs/BrowserExtension/LiveSub-BrowserExtension.md`
- tag4: `docs/OpenMode/LiveSub-OpenMode.md`
- tag5: `docs/RuntimeReview/LiveSub-RuntimeReview.md`
- tag6: `docs/EngineeringRules/LiveSub-EngineeringRules.md`
- tag7: `docs/LocalModel/LiveSub-LocalModel.md`
- tag8: `docs/Installer/LiveSub-Installer.md`
- tag9: `docs/Release/LiveSub-Release.md`
- tag10: `docs/Release/LiveSub-ReleaseNotes-0.0.2-beta.md`
- tag11: `docs/LanguagePacks/LiveSub-LanguagePacks.md`

## English

This document describes LiveSub module boundaries after the split. Chinese comes first, then English.

### tag1: Goals
- tag1: Each module owns one job
- tag2: Directories are regrouped by module so files are easier to find and replace
- tag3: Docs and code use the same module names
- tag4: Naming still uses PascalCase functions, camelCase variables, and UPPER_CASE constants

### tag2: Native modules
- tag1: `native/src/app`: program entry
- tag2: `native/src/core`: paths, settings, keys, cache, HTTP, and JSON
- tag3: `native/src/engine`: subtitle, manga, and translation orchestration
- tag4: `native/src/providers`: demo, local, and cloud providers
- tag5: `native/src/openmode`: resident compact open-mode OCR and machine translation
- tag6: `native/src/review`: run ids and local logs
- tag7: `native/src/server`: local middle-layer API
- tag8: `native/src/ui`: TUI, capture, and desktop overlay

### tag3: Extension modules
- tag1: `extension/background`: local service calls and capture control
- tag2: `extension/content`: subtitle overlay, manga covers, and page text replacement
- tag3: `extension/popup`: connection, language, and open-mode switch
- tag4: `extension/offscreen`: tab audio capture

### tag4: Doc modules
- tag1: `docs/ModuleLayout/LiveSub-ModuleLayout.md`
- tag2: `docs/LocalService/LiveSub-LocalService.md`
- tag3: `docs/BrowserExtension/LiveSub-BrowserExtension.md`
- tag4: `docs/OpenMode/LiveSub-OpenMode.md`
- tag5: `docs/RuntimeReview/LiveSub-RuntimeReview.md`
- tag6: `docs/EngineeringRules/LiveSub-EngineeringRules.md`
- tag7: `docs/LocalModel/LiveSub-LocalModel.md`
- tag8: `docs/Installer/LiveSub-Installer.md`
- tag9: `docs/Release/LiveSub-Release.md`
- tag10: `docs/Release/LiveSub-ReleaseNotes-0.0.2-beta.md`
- tag11: `docs/LanguagePacks/LiveSub-LanguagePacks.md`
