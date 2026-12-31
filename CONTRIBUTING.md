# Contributing/LiveSub-Contributing

欢迎参与 LiveSub。提交前请先阅读本规范。文档默认中英双语，先中文后英文；也可以只写其中一种语言。

## 中文

### tag1: 参与方式
- tag1: 可以提 Issue 讨论问题或建议
- tag2: 可以从自己的分支提交 Pull Request
- tag3: 合并 Pull Request 只使用 Squash，不使用 merge commit，也不使用 rebase 合并

### tag2: 标题写法
- tag1: 文档目录名、文件名和文档标题使用英文，不出现中文
- tag2: 文档标题使用 `Purpose/LiveSub-Purpose`，例如 `Contributing/LiveSub-Contributing`
- tag3: 提交说明和 Pull Request 标题使用 `目的/工具-目的`
- tag4: 提交示例：`实时字幕翻译/LiveSub-实时字幕翻译`

### tag3: 命名规范
- tag1: 函数使用大驼峰，例如 `TranslateText`
- tag2: 变量使用小驼峰，例如 `targetLang`
- tag3: 常量使用全大写，例如 `MAX_LINES`
- tag4: 名字不以 `_` 开头

### tag4: 列举写法
说明条目统一写成 `tag1: 说明文字`

示例：
- tag1: 先写结论
- tag2: 再写原因
- tag3: 最后写验证方式

### tag5: 提交前检查
- tag1: 不要提交密钥、token、本机缓存或 `%APPDATA%\LiveSub` 里的本地文件
- tag2: 提交 Pull Request 前，至少跑通相关构建或测试
- tag3: Pull Request 需要写清改动内容、验证方式和结果

### tag6: AI 协助注明
使用了 AI 协助时，在 Pull Request 末尾注明，便于后续审计。这不是排斥 AI，只是把协助来源写清楚。

格式：
`AI协助: Grok 4.7 / Cursor Agent`

## English

### tag1: How to contribute
- tag1: Open an Issue to discuss bugs or suggestions
- tag2: Submit a Pull Request from your own branch
- tag3: Pull Requests are merged with Squash only, not merge commits or rebase merges

### tag2: Title format
- tag1: Document folder names, file names, and document titles use English only
- tag2: Document titles use `Purpose/LiveSub-Purpose`, for example `Contributing/LiveSub-Contributing`
- tag3: Commit messages and Pull Request titles use `目的/工具-目的`
- tag4: Commit example: `实时字幕翻译/LiveSub-实时字幕翻译`

### tag3: Naming rules
- tag1: Functions use PascalCase, for example `TranslateText`
- tag2: Variables use camelCase, for example `targetLang`
- tag3: Constants use UPPER_CASE, for example `MAX_LINES`
- tag4: Names must not start with `_`

### tag4: List format
List items use `tag1: description`

Examples:
- tag1: State the conclusion first
- tag2: Then explain the reason
- tag3: End with how it was verified

### tag5: Checks before submit
- tag1: Do not commit secrets, tokens, local cache, or files from `%APPDATA%\LiveSub`
- tag2: Run the related build or tests before opening a Pull Request
- tag3: The Pull Request must describe the change, how it was verified, and the result

### tag6: AI assistance note
If AI helped, note it at the end of the Pull Request so later audits are easier. This is for traceability, not a rejection of AI.

Format:
`AI协助: Grok 4.7 / Cursor Agent`
