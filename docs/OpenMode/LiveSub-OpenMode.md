# Open Mode/LiveSub-Open Mode

本文单独说明 LiveSub 的宽松模式。文档先中文后英文。

## 中文

### tag1: 目标
- tag1: 宽松模式可关可开，默认关闭
- tag2: 打开后，漫画和文本翻译只走 OCR 与机器翻译
- tag3: 打开后，不再把图片或原文发给云端看图模型或大模型
- tag4: 软件本身不按作品系列做额外内容审查

### tag2: 开关
- tag1: 设置字段为 `openMode`
- tag2: TUI 菜单 8 可以切换
- tag3: 插件弹窗也可以切换
- tag4: 关闭时，继续使用原来的云端看图和大模型翻译

### tag3: 打开后的漫画流程
- tag1: 本地 RapidOCR 找出文字块和位置
- tag2: 本地 Argos 机器翻译把原文译成目标语言
- tag3: 译文按识别框盖回画面
- tag4: 结果写入独立缓存键，避免和普通模式互相覆盖

### tag4: 打开后的翻译流程
- tag1: 字幕译文和单句翻译也只走机器翻译
- tag2: 机器翻译失败时保留原文，并给出完整说明
- tag3: 不回退到演示模式，也不改走大模型

### tag5: 依赖
- tag1: 需要本机 Python
- tag2: 需要安装 `rapidocr` 与 `argostranslate`
- tag3: 可用 `scripts/install-open-mode.ps1` 安装
- tag4: 辅助脚本位于 `helpers/OpenModePipeline.py`

### tag6: 失败处理
- tag1: OCR 不可用时，明确说明需要先安装宽松模式依赖
- tag2: 没有识别到文字时，说明当前页没有可翻译文本
- tag3: 日志只记录阶段和结果，不写密钥

## English

This document describes LiveSub open mode as a separate module. Chinese comes first, then English.

### tag1: Goals
- tag1: Open mode can be turned on or off, and is off by default
- tag2: When it is on, manga and text translation use only OCR and machine translation
- tag3: When it is on, images and source text are not sent to cloud vision models or LLMs
- tag4: The software itself does not add extra content review by series

### tag2: Switch
- tag1: The setting field is `openMode`
- tag2: TUI menu 8 can toggle it
- tag3: The extension popup can also toggle it
- tag4: When it is off, the original cloud vision and LLM translation path stays in use

### tag3: Manga flow when open mode is on
- tag1: Local RapidOCR finds text blocks and positions
- tag2: Local Argos machine translation converts the source text into the target language
- tag3: The translation is covered back onto the detected boxes
- tag4: Results use a separate cache key so they do not overwrite normal-mode cache

### tag4: Translation flow when open mode is on
- tag1: Subtitle translation and single-sentence translation also use only machine translation
- tag2: If machine translation fails, the original text is kept and a full sentence is shown
- tag3: The flow does not fall back to demo mode or to an LLM

### tag5: Dependencies
- tag1: Local Python is required
- tag2: `rapidocr` and `argostranslate` must be installed
- tag3: `scripts/install-open-mode.ps1` can install them
- tag4: The helper script is `helpers/OpenModePipeline.py`

### tag6: Failure handling
- tag1: If OCR is unavailable, the notice says the open-mode dependencies must be installed first
- tag2: If no text is found, the notice says the current page has no text to translate
- tag3: Logs record stage and result only, and do not write secrets
