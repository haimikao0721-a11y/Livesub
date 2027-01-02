# Release Notes/LiveSub-Release Notes 0.0.2-beta

## 中文

### tag1: 版本
- tag1: LiveSub beta 0.0.2
- tag2: 标签 `v0.0.2-beta`
- tag3: 安装包 `LiveSub-0.0.2-beta-Setup.exe`
- tag4: 上一版是 beta 0.0.1，说明在 `docs/Release/LiveSub-ReleaseNotes-0.0.1-beta.md`

### tag2: 相对 0.0.1 更新了什么
- tag1: 桌面改成 Qt 窗口，侧栏可以折叠，滚动条改成刻度方式
- tag2: 内置中文、英语、日语、韩语、西班牙语、法语、德语、俄语，也可以插入其他语言包
- tag3: 侧栏不再重复显示程序图标和 LiveSub 标题
- tag4: 网页文字替换后，页面新出现或改写的文字会继续换成译文，关闭实时翻译不会把已替换文字还原
- tag5: 插件弹窗按连接、实时翻译、网页文字和模式分开，恢复网页文字后会提示已经恢复
- tag6: 翻译和复查会带回运行编号，帮助页打开时会刷新运行记录
- tag7: 空音频和空图片不再生成演示字幕或演示漫画译文
- tag8: 云端模型服务可以申请密钥，选用的翻译引擎会立即生效
- tag9: 再次安装到同一位置时，会换成新的程序文件，并保留设置、密钥、令牌和缓存

### tag3: 安装包文件夹
- tag1: `app/`
- tag2: `extension/`
- tag3: `helpers/`
- tag4: `docs/`
- tag5: `locales/`
- tag6: `VERSION`

### tag4: 注意
- tag1: 这是测试版
- tag2: 安装包保持轻量，不内置大模型
- tag3: 本地模式需要本机已安装对应轻量依赖
- tag4: 重新加载浏览器插件后，才会用上这一版的插件界面和网页替换
- tag5: 同一位置更新时，如果该位置的 LiveSub 正在运行，安装程序会先关掉它

## English

### tag1: Version
- tag1: LiveSub beta 0.0.2
- tag2: Tag `v0.0.2-beta`
- tag3: Installer `LiveSub-0.0.2-beta-Setup.exe`
- tag4: The previous build is beta 0.0.1, described in `docs/Release/LiveSub-ReleaseNotes-0.0.1-beta.md`

### tag2: What changed since 0.0.1
- tag1: The desktop app is now a Qt window with a collapsible sidebar and a tick-style scrollbar
- tag2: Chinese, English, Japanese, Korean, Spanish, French, German, and Russian are built in, and other language packs can be inserted
- tag3: The sidebar no longer repeats the app icon or the LiveSub title
- tag4: After page text is replaced, newly appearing or rewritten text keeps being translated, and turning live translation off does not restore replaced text
- tag5: The extension popup groups connection, live translation, page text, and mode, and restore now reports that page text was restored
- tag6: Translate and review results carry a run id, and opening Help refreshes the run list
- tag7: Empty audio and empty images no longer create demo subtitles or demo manga text
- tag8: Cloud model services can open the key signup page, and the selected translation engine takes effect immediately
- tag9: Installing again into the same folder replaces the program files and keeps settings, keys, token, and cache

### tag3: Package folders
- tag1: `app/`
- tag2: `extension/`
- tag3: `helpers/`
- tag4: `docs/`
- tag5: `locales/`
- tag6: `VERSION`

### tag4: Notes
- tag1: This is a beta build
- tag2: The installer stays lightweight and does not bundle a large model
- tag3: Local mode needs the matching compact dependencies on the machine
- tag4: Reload the browser extension to use this build's popup and page replacement
- tag5: If LiveSub from that folder is running, a same-folder update closes it first
