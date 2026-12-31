# 运行复查链路/LiveSub-运行复查链路

本文先设计 LiveSub 的全链路机制：运行、报错、日志、复查。当前只定方案，不在这一步改运行代码。文档先中文后英文。

## 中文

### tag1: 目标
- tag1: 每一次运行都能被追踪
- tag2: 每一次报错都能看懂，并知道下一步做什么
- tag3: 日志只留在本机，方便复查，不泄露密钥
- tag4: 出问题后可以按同一条链路回头核对

### tag2: 链路顺序
一次完整处理按这个顺序走：

- tag1: 运行：插件或 TUI 发起请求，本机中间层开始处理
- tag2: 报错：任一步失败时，生成统一错误结果
- tag3: 日志：把这次运行的关键步骤写进本机日志
- tag4: 复查：用同一次运行编号，把运行、报错、日志对起来看

### tag3: 运行
- tag1: 每次请求生成一个 `traceId`
- tag2: 运行阶段至少包括：接收请求、读缓存、识别或识图、翻译、回写结果
- tag3: 每个阶段记录开始时间、结束时间、使用的引擎、是否命中缓存
- tag4: 界面只展示用户需要知道的状态，例如“正在识别”“已改用本地引擎”“未检测到人声”

### tag4: 报错
- tag1: 错误统一包含 `traceId`、错误码、用户可读说明、建议动作
- tag2: 用户看到的是完整句子，例如“识别服务暂时不可用，已尝试本地引擎。”
- tag3: 不把密钥、token、完整请求原文写进报错
- tag4: 可恢复错误先降级，例如 API 失败后改走本地；不可恢复错误再提示用户处理

建议错误码：
- tag1: `AUTH_MISSING`：未配置密钥
- tag2: `PROVIDER_FAILED`：服务商调用失败
- tag3: `LOCAL_UNAVAILABLE`：本地引擎不可用
- tag4: `CACHE_FAILED`：缓存读写失败
- tag5: `INVALID_INPUT`：音频或图片输入无效
- tag6: `UNAUTHORIZED`：本机令牌不正确

### tag5: 日志
- tag1: 日志目录放在 `%APPDATA%\LiveSub\logs\`
- tag2: 每条日志至少包含时间、`traceId`、阶段、结果、耗时
- tag3: 日志分级：`info`、`warn`、`error`
- tag4: 默认保留最近日志，并限制单文件大小，避免占满磁盘
- tag5: 日志不写密钥、token、原始密钥文件内容

### tag6: 复查
- tag1: TUI 增加“按 traceId 复查”
- tag2: 复查时按时间顺序列出：运行阶段、报错、日志、最终结果
- tag3: 可以核对这次是否命中缓存、是否发生降级、字幕或漫画结果是什么
- tag4: 复查结果用于修问题，不自动改用户缓存，除非用户明确要求

### tag7: 流畅的内容
- tag1: 界面提示、报错和复查说明都用完整句子
- tag2: 先说发生了什么，再说系统做了什么，最后说用户可以做什么
- tag3: 同一件事只用一种说法，避免“失败了”“出错了”“异常”混用
- tag4: 中文界面默认中文；如需英文，另给对应英文句子

示例：
- tag1: 不顺：`PROVIDER_FAILED`
- tag2: 流畅：`翻译服务暂时不可用。已保留原文，你可以稍后重试，或改用本地引擎。`

### tag8: 第一版落地顺序
- tag1: 先加 `traceId` 和本机日志
- tag2: 再统一报错结构
- tag3: 然后在 TUI 做复查入口
- tag4: 最后把插件提示改成同一套流畅文案

## English

This document designs LiveSub's full chain: run, error, log, and review. This step only sets the plan and does not change runtime code yet. Chinese comes first, then English.

### tag1: Goals
- tag1: Every run can be traced
- tag2: Every error is readable and says what to do next
- tag3: Logs stay on the local machine and do not leak secrets
- tag4: After a problem, the same chain can be reviewed

### tag2: Chain order
- tag1: Run: the extension or TUI starts a request, and the local middle layer processes it
- tag2: Error: if any step fails, return one unified error result
- tag3: Log: write the key steps of this run to a local log
- tag4: Review: use the same run id to inspect run, error, and log together

### tag3: Run
- tag1: Each request gets a `traceId`
- tag2: Stages include receiving the request, reading cache, recognition or image reading, translation, and returning the result
- tag3: Each stage records start time, end time, engine used, and whether cache hit
- tag4: The UI only shows what the user needs, such as recognizing, switched to local engine, or no speech detected

### tag4: Error
- tag1: Every error includes `traceId`, error code, readable message, and suggested action
- tag2: The user sees a full sentence, for example "The recognition service is unavailable. LiveSub tried the local engine."
- tag3: Errors must not include secrets, tokens, or full raw requests
- tag4: Recoverable errors fall back first; unrecoverable errors then ask the user to act

Suggested error codes:
- tag1: `AUTH_MISSING`: API key is not configured
- tag2: `PROVIDER_FAILED`: provider call failed
- tag3: `LOCAL_UNAVAILABLE`: local engine is unavailable
- tag4: `CACHE_FAILED`: cache read or write failed
- tag5: `INVALID_INPUT`: audio or image input is invalid
- tag6: `UNAUTHORIZED`: local token is incorrect

### tag5: Log
- tag1: Logs live in `%APPDATA%\LiveSub\logs\`
- tag2: Each line includes time, `traceId`, stage, result, and duration
- tag3: Levels are `info`, `warn`, and `error`
- tag4: Keep recent logs and limit file size so the disk does not fill up
- tag5: Logs must not write secrets, tokens, or key-file contents

### tag6: Review
- tag1: Add "review by traceId" in the TUI
- tag2: Review lists run stages, errors, logs, and the final result in time order
- tag3: It can check cache hit, fallback, and the subtitle or manga result
- tag4: Review is for diagnosis and does not change user cache unless the user asks

### tag7: Fluent wording
- tag1: UI tips, errors, and review text use full sentences
- tag2: First say what happened, then what the system did, then what the user can do
- tag3: Use one wording for the same event
- tag4: The Chinese UI defaults to Chinese; English sentences can be provided separately

Example:
- tag1: Not fluent: `PROVIDER_FAILED`
- tag2: Fluent: `The translation service is unavailable. The original text was kept. You can retry later or switch to a local engine.`

### tag8: First implementation order
- tag1: Add `traceId` and local logs first
- tag2: Then unify the error structure
- tag3: Then add a TUI review entry
- tag4: Finally align extension messages to the same fluent wording
