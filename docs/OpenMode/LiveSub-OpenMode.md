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
- tag1: 本机常驻轻量引擎先做 OCR，再做机器翻译
- tag2: 译文按识别框盖回画面
- tag3: 结果写入独立缓存键，避免和普通模式互相覆盖
- tag4: 机器翻译允许近似结果，优先保证速度和体积

### tag4: 轻量依赖
- tag1: OCR 使用 RapidOCR 移动端模型
- tag2: 翻译直接使用 CTranslate2 和 SentencePiece，不安装 PyTorch、Stanza、SpaCy
- tag3: 默认只下载日译英和英译中模型，其他语言组合首次使用时再下载
- tag4: 可用 `scripts/install-open-mode.ps1` 安装
- tag5: 常驻脚本位于 `helpers/OpenModeWorker.py`

### tag5: 内置词典
- tag1: 设置字段为 `openDict`，默认开启
- tag2: 词典只覆盖常见短句，体积很小
- tag3: TUI 菜单 9 和插件弹窗都可以按需开关
- tag4: 词典未命中时，继续走轻量机器翻译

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
- tag1: A resident compact local engine runs OCR first, then machine translation
- tag2: The translation is covered back onto the detected boxes
- tag3: Results use a separate cache key so they do not overwrite normal-mode cache
- tag4: Machine translation may be approximate, with speed and size first

### tag4: Compact dependencies
- tag1: OCR uses RapidOCR mobile models
- tag2: Translation uses CTranslate2 and SentencePiece directly, without PyTorch, Stanza, or SpaCy
- tag3: The default install downloads only Japanese-to-English and English-to-Chinese models; other pairs download on first use
- tag4: `scripts/install-open-mode.ps1` can install them
- tag5: The resident helper is `helpers/OpenModeWorker.py`

### tag5: Built-in dictionary
- tag1: The setting field is `openDict`, and it is on by default
- tag2: The dictionary covers common short lines and stays small
- tag3: TUI menu 9 and the extension popup can turn it on or off as needed
- tag4: If the dictionary misses, compact machine translation continues

### tag6: Failure handling
- tag1: If OCR is unavailable, the notice says the open-mode dependencies must be installed first
- tag2: If no text is found, the notice says the current page has no text to translate
- tag3: Logs record stage and result only, and do not write secrets
