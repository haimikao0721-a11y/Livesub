# Local Service/LiveSub-Local Service

本文说明 LiveSub 本机中间层。文档先中文后英文。

## 中文

### tag1: 职责
- tag1: 只监听 `127.0.0.1`
- tag2: 保存密钥、设置、缓存和日志
- tag3: 向插件提供字幕、漫画、翻译和复查接口
- tag4: 密钥不发给网页和插件

### tag2: 主要接口
- tag1: `/health`：检查服务是否在线
- tag2: `/v1/bootstrap`：读取设置、服务商状态和本地大模型是否可用
- tag3: `/v1/video/chunk`：处理视频音频片段
- tag4: `/v1/video/captions`：翻译视频字幕轨
- tag5: `/v1/video/cues`：按时间点读取已缓存字幕
- tag6: `/v1/manga/page`：处理漫画页
- tag7: `/v1/translate`：翻译一句文本
- tag8: `/v1/translate/batch`：翻译一组网页文字
- tag9: `/v1/review`：按运行编号复查

### tag3: 调用关系
- tag1: 服务层接收请求
- tag2: 引擎层决定走缓存、普通模式或宽松模式
- tag3: 服务商模块负责识别、翻译和看图
- tag4: 复查模块记录本次运行

## English

This document describes the LiveSub local middle layer. Chinese comes first, then English.

### tag1: Duties
- tag1: Listen only on `127.0.0.1`
- tag2: Store keys, settings, cache, and logs
- tag3: Provide subtitle, manga, translate, and review APIs to the extension
- tag4: Keep keys away from web pages and the extension

### tag2: Main APIs
- tag1: `/health`: check whether the service is online
- tag2: `/v1/bootstrap`: read settings, provider status, and whether a local large model is available
- tag3: `/v1/video/chunk`: process a video audio chunk
- tag4: `/v1/video/captions`: translate a video caption track
- tag5: `/v1/video/cues`: load cached cues for a playback time
- tag6: `/v1/manga/page`: process a manga page
- tag7: `/v1/translate`: translate one sentence
- tag8: `/v1/translate/batch`: translate a group of page texts
- tag9: `/v1/review`: review by run id

### tag3: Call flow
- tag1: The server module receives the request
- tag2: The engine decides cache, normal mode, or open mode
- tag3: The provider module handles recognition, translation, and vision
- tag4: The review module records this run
