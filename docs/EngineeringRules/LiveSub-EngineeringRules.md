# Engineering Rules/LiveSub-Engineering Rules

本文汇总 LiveSub 的工程规范。详细贡献流程仍以 `CONTRIBUTING.md` 为准。文档先中文后英文。

## 中文

### tag1: 标题
- tag1: 文档目录名、文件名和文档标题使用英文，不出现中文
- tag2: 文档标题使用 `Purpose/LiveSub-Purpose`，例如 `Module Layout/LiveSub-Module Layout`
- tag3: 提交和 Pull Request 仍使用 `目的/工具-目的`

### tag2: 命名
- tag1: 函数使用大驼峰，例如 `ProcessManga`
- tag2: 变量使用小驼峰，例如 `targetLang`
- tag3: 常量使用全大写，例如 `DEFAULT_PORT`
- tag4: 名字不以 `_` 开头

### tag3: 文档
- tag1: 默认中英双语，先中文后英文
- tag2: 列举使用 `tag1: 说明文字`
- tag3: 每个模块有对应说明文档

### tag4: 提交
- tag1: 不提交密钥、token 和本机缓存
- tag2: 提交前跑通相关构建或测试
- tag3: Pull Request 末尾注明 `AI协助: Grok 4.7 / Cursor Agent`
- tag4: 合并只使用 Squash

## English

This document summarizes LiveSub engineering rules. Contribution flow still follows `CONTRIBUTING.md`. Chinese comes first, then English.

### tag1: Titles
- tag1: Document folder names, file names, and document titles use English only
- tag2: Document titles use `Purpose/LiveSub-Purpose`, for example `Module Layout/LiveSub-Module Layout`
- tag3: Commits and Pull Requests still use `目的/工具-目的`

### tag2: Naming
- tag1: Functions use PascalCase, for example `ProcessManga`
- tag2: Variables use camelCase, for example `targetLang`
- tag3: Constants use UPPER_CASE, for example `DEFAULT_PORT`
- tag4: Names must not start with `_`

### tag3: Docs
- tag1: Docs default to Chinese first and English after
- tag2: Lists use `tag1: description`
- tag3: Each module has its own notes

### tag4: Submit
- tag1: Do not commit secrets, tokens, or local cache
- tag2: Run the related build or tests before submit
- tag3: End the Pull Request with `AI协助: Grok 4.7 / Cursor Agent`
- tag4: Merge with Squash only
