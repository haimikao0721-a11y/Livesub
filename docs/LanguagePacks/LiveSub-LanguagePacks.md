# Language Packs/LiveSub-Language Packs

本文说明 LiveSub 的语言包。文档先中文后英文。

## 中文

### tag1: 目标
- tag1: 界面语言和目标语言使用同一套语言包
- tag2: 内置八种常用语言：中文、英语、日语、韩语、西班牙语、法语、德语、俄语
- tag3: 可以把新的语言包 JSON 插入本机目录后继续选用

### tag2: 文件位置
- tag1: 源文件在 `locales/`
- tag2: 程序运行时读取可执行文件旁的 `locales/`
- tag3: 用户插入的语言包放在 `%APPDATA%\LiveSub\locales\`
- tag4: 插件弹窗读取 `extension/locales/`，连上本机服务后改用服务返回的语言包

### tag3: 语言包写法
- tag1: 文件名使用语言代码，例如 `it.json`
- tag2: `code` 是语言代码，`name` 是该语言自己的名称
- tag3: `langNames` 写出各语言在当前界面语言里的名称
- tag4: `strings` 写出界面文字。缺少的条目会回退到中文语言包

### tag4: 使用
- tag1: 在设置页选择界面语言，窗口会立即换成对应语言包
- tag2: 在语言和引擎页选择目标语言和源语言
- tag3: 安装包也可以选择这八种首选语言

## English

This document describes LiveSub language packs. Chinese comes first, then English.

### tag1: Goals
- tag1: Interface language and target language use the same language packs
- tag2: Eight common languages are built in: Chinese, English, Japanese, Korean, Spanish, French, German, and Russian
- tag3: A new language pack JSON can be inserted into the local folder and then selected

### tag2: File locations
- tag1: Source files are in `locales/`
- tag2: The app reads `locales/` next to the executable
- tag3: User-inserted packs go in `%APPDATA%\LiveSub\locales\`
- tag4: The extension popup reads `extension/locales/`, then uses packs returned by the local service after connecting

### tag3: Pack format
- tag1: The file name uses the language code, for example `it.json`
- tag2: `code` is the language code, and `name` is the language's own name
- tag3: `langNames` lists each language name in the current interface language
- tag4: `strings` holds interface text. Missing entries fall back to the Chinese pack

### tag4: Usage
- tag1: Choose the interface language on the Settings page. The window switches to that pack immediately
- tag2: Choose the target and source languages on the Language and engine page
- tag3: The installer can also choose these eight preferred languages
