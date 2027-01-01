# Browser Extension/LiveSub-Browser Extension

本文说明 LiveSub 浏览器插件模块。文档先中文后英文。

## 中文

### tag1: 职责
- tag1: 采集当前页音频、视频字幕轨和漫画图片
- tag2: 把请求发给本机服务
- tag3: 在页面上按播放时间叠加字幕和漫画译文，也可以替换当前可见文字
- tag4: 不保存 API 密钥

### tag2: 文件分工
- tag1: `background/BackgroundMain.js`：开关、采集和本机接口
- tag2: `content/OverlayUi.js`：字幕层和页面按钮
- tag3: `content/MangaOverlay.js`：可见漫画识别与覆盖
- tag4: `content/ContentMain.js`：页面消息入口
- tag5: `content/PageTextReplace.js`：收集并替换当前可见文字，页面更新后继续替换新文字
- tag6: `content/MediaPipeline.js`：读取字幕轨、预拆音轨，并按播放时间显示字幕
- tag7: `popup/PopupMain.js`：连接、语言、宽松模式、内置词典和可选本地大模型。弹窗按连接、实时翻译、网页文字和模式分开
- tag8: `offscreen/OffscreenMain.js`：页内录音和音轨预分析，并转成识别接口需要的 WAV

### tag3: 使用顺序
- tag1: 先启动本机服务
- tag2: 在弹窗里保存端口和令牌
- tag3: 打开视频或漫画页后开启翻译
- tag4: 需要时再打开宽松模式
- tag5: 宽松模式里可以按需开关内置词典
- tag6: 电脑带得动时，可以改用可选的本地大模型
- tag7: 需要时可以替换当前可见网页文字，页面更新后会继续替换新出现的文字，也可以再恢复原文
- tag8: 看视频时会同时尝试字幕轨、音轨预分析和页内采集，以适配不同网站
- tag9: 关闭实时翻译只收起字幕和漫画覆盖，已经替换的网页文字会保留，需要时再恢复原文

## English

This document describes the LiveSub browser extension modules. Chinese comes first, then English.

### tag1: Duties
- tag1: Capture current-page audio, video caption tracks, and manga images
- tag2: Send requests to the local service
- tag3: Overlay timed subtitles and manga translations on the page, and replace visible page text
- tag4: Do not store API keys

### tag2: File split
- tag1: `background/BackgroundMain.js`: toggle, capture, and local APIs
- tag2: `content/OverlayUi.js`: subtitle layer and page button
- tag3: `content/MangaOverlay.js`: visible manga recognition and covers
- tag4: `content/ContentMain.js`: page message entry
- tag5: `content/PageTextReplace.js`: collect and replace visible page text, then keep replacing text that appears later
- tag6: `content/MediaPipeline.js`: read caption tracks, prefetch audio, and show cues by playback time
- tag7: `popup/PopupMain.js`: connection, language, open mode, built-in dictionary, and optional local large model. The popup groups connection, live translation, page text, and mode
- tag8: `offscreen/OffscreenMain.js`: in-tab recording and audio prefetch, converted to WAV for recognition

### tag3: Usage order
- tag1: Start the local service first
- tag2: Save the port and token in the popup
- tag3: Open a video or manga page, then turn translation on
- tag4: Turn open mode on when needed
- tag5: In open mode, the built-in dictionary can be turned on or off as needed
- tag6: When the computer can run it, the optional local large model can be selected
- tag7: Visible page text can be replaced when needed, newly appearing text keeps being replaced, and the original text can be restored
- tag8: While watching video, LiveSub tries caption tracks, audio prefetch, and tab capture so different sites can still work
- tag9: Turning live translation off only clears subtitles and manga covers. Replaced page text stays until it is restored
