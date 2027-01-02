let uiStrings = {};
let langNames = {};
let targetCodes = ["zh", "en", "ja", "ko", "es", "fr", "de", "ru"];
let popupConnected = false;

function Text(key, fallback) {
  return uiStrings[key] || fallback || key;
}

function LangLabel(code) {
  return langNames[code] || code;
}

function SetStatus(text, tone) {
  const status = document.getElementById("status");
  status.textContent = text;
  status.dataset.tone = tone || "";
}

function SetActionsEnabled(connected) {
  ["toggleBtn", "bilingualBtn", "replacePageBtn", "restorePageBtn", "openModeBtn", "targetLang", "engineSelect"].forEach((id) => {
    document.getElementById(id).disabled = !connected;
  });
}

async function LoadBundledPack(code) {
  const lang = code || "zh";
  try {
    const response = await fetch(chrome.runtime.getURL("locales/" + lang + ".json"));
    if (!response.ok) {
      return;
    }
    const pack = await response.json();
    uiStrings = pack.strings || {};
    langNames = pack.langNames || {};
  } catch (error) {
  }
}

function FillTargetLang(selected) {
  const select = document.getElementById("targetLang");
  select.innerHTML = "";
  for (const code of targetCodes) {
    const option = document.createElement("option");
    option.value = code;
    option.textContent = LangLabel(code);
    select.appendChild(option);
  }
  select.value = selected || "zh";
}

function ApplyPopupText() {
  SetStatus(Text("popupConnecting", "正在连接本机服务..."));
  document.getElementById("connSummary").textContent = Text("popupConnection", "连接");
  document.getElementById("liveTitle").textContent = Text("popupLiveSection", "实时翻译");
  document.getElementById("pageTitle").textContent = Text("popupPageSection", "网页文字");
  document.getElementById("pageHint").textContent = Text("popupPageHint", "替换后，页面新出现的文字也会继续换成译文。");
  document.getElementById("modeTitle").textContent = Text("popupModeSection", "模式");
  document.getElementById("portLabel").textContent = Text("popupPort", "本机端口");
  document.getElementById("tokenLabel").textContent = Text("popupToken", "本机令牌");
  document.getElementById("tokenInput").placeholder = Text("popupTokenPlaceholder", "来自 %APPDATA%\\LiveSub\\token.txt");
  document.getElementById("saveConnBtn").textContent = Text("popupSaveConn", "保存连接");
  document.getElementById("targetLabel").textContent = Text("targetLang", "目标语言");
  document.getElementById("engineLabel").textContent = Text("popupEngine", "翻译和漫画引擎");
  document.getElementById("engineSelect").querySelector("option[value='aliyun']").textContent = Text("nameAliyun", "阿里云");
  document.getElementById("engineSelect").querySelector("option[value='custom']").textContent = Text("nameCustom", "自定义服务");
  document.getElementById("engineSelect").querySelector("option[value='local']").textContent = Text("popupLocalOptional", "本地大模型（可选）");
  document.getElementById("engineSelect").querySelector("option[value='demo']").textContent = Text("nameDemo", "演示模式");
  document.getElementById("localLlmStatus").textContent = Text("popupLocalDefault", "本地大模型默认不安装");
  document.getElementById("toggleBtn").textContent = Text("popupToggleOn", "开启实时翻译");
  document.getElementById("bilingualBtn").textContent = Text("popupBilingualOff", "双语已关闭");
  document.getElementById("openModeBtn").textContent = Text("popupOpenModeOn", "开启宽松模式");
  document.getElementById("openDictBtn").textContent = Text("popupDictOff", "关闭内置词典");
  document.getElementById("replacePageBtn").textContent = Text("popupReplace", "替换网页文字");
  document.getElementById("restorePageBtn").textContent = Text("popupRestore", "恢复网页文字");
}

async function LoadState() {
  try {
    await LoadStateNow();
  } finally {
    document.body.dataset.ready = "true";
  }
}

async function LoadStateNow() {
  const stored = await chrome.storage.local.get(["livesubPort", "livesubToken"]);
  document.getElementById("portInput").value = stored.livesubPort || 17890;
  document.getElementById("tokenInput").value = stored.livesubToken || "";
  const state = await chrome.runtime.sendMessage({ type: "GetState" });
  if (state && state.languages) {
    uiStrings = state.languages.strings || uiStrings;
    langNames = state.languages.langNames || langNames;
    if (state.languages.targetCodes && state.languages.targetCodes.length) {
      targetCodes = state.languages.targetCodes;
    }
  } else if (state && state.uiLang) {
    await LoadBundledPack(state.uiLang);
  }
  ApplyPopupText();
  popupConnected = !!(state && state.connected);
  document.getElementById("connBox").open = !popupConnected;
  SetActionsEnabled(popupConnected);
  document.getElementById("toggleBtn").textContent = state && state.enabled ? Text("popupToggleOff", "关闭实时翻译") : Text("popupToggleOn", "开启实时翻译");
  document.getElementById("bilingualBtn").textContent = state && state.bilingual ? Text("popupBilingualOn", "双语已开启") : Text("popupBilingualOff", "双语已关闭");
  FillTargetLang((state && state.targetLang) || "zh");
  if (!popupConnected) {
    SetStatus(Text("popupDisconnected", "未连接到本机 LiveSub，请先启动桌面程序并保存令牌。"), "warn");
    document.getElementById("openDictBtn").disabled = true;
    document.getElementById("openDictBtn").title = Text("popupDictNeedOpen", "内置词典在宽松模式里使用。");
    return;
  }
  const engineSelect = document.getElementById("engineSelect");
  const selectedEngine = engineSelect.querySelector("option[value='" + (state.translateProvider || "deepseek") + "']");
  const engineName = state.translateProvider === "local" ? Text("nameLocal", "本地大模型") : state.translateProvider === "demo" ? Text("nameDemo", "演示模式") : (selectedEngine ? selectedEngine.textContent : state.translateProvider);
  if (state.openMode) {
    SetStatus((state.enabled ? Text("popupEnabled", "实时翻译已开启") : Text("popupConnected", "本机服务已连接")) + "。" + Text("popupOpenModeActive", "当前使用本地机器翻译。"), state.enabled ? "ok" : "");
  } else {
    SetStatus((state.enabled ? Text("popupEnabled", "实时翻译已开启") : Text("popupConnected", "本机服务已连接")) + "。" + Text("popupCurrentEngine", "当前引擎：") + engineName, state.enabled ? "ok" : "");
  }
  document.getElementById("openModeBtn").textContent = state.openMode ? Text("popupOpenModeOff", "关闭宽松模式") : Text("popupOpenModeOn", "开启宽松模式");
  document.getElementById("openDictBtn").textContent = state.openDict ? Text("popupDictOff", "关闭内置词典") : Text("popupDictOn", "开启内置词典");
  document.getElementById("openDictBtn").disabled = !state.openMode;
  document.getElementById("openDictBtn").title = state.openMode ? "" : Text("popupDictNeedOpen", "内置词典在宽松模式里使用。");
  engineSelect.value = state.translateProvider || "deepseek";
  const localStatus = document.getElementById("localLlmStatus");
  if (state.localLlmAvailable) {
    localStatus.textContent = Text("popupLocalDetected", "已检测到本地大模型") + (state.localLlmModel ? "：" + state.localLlmModel : "");
  } else {
    localStatus.textContent = Text("popupLocalMissing", "未检测到本地大模型。电脑带得动时再安装，默认不打包。");
  }
}

document.getElementById("saveConnBtn").addEventListener("click", async () => {
  const port = Number(document.getElementById("portInput").value || 17890);
  const token = document.getElementById("tokenInput").value.trim();
  await chrome.runtime.sendMessage({ type: "SaveConnection", port, token });
  await LoadState();
});

document.getElementById("toggleBtn").addEventListener("click", async () => {
  await chrome.runtime.sendMessage({ type: "Toggle" });
  await LoadState();
});

document.getElementById("bilingualBtn").addEventListener("click", async () => {
  await chrome.runtime.sendMessage({ type: "ToggleBilingual" });
  await LoadState();
});

document.getElementById("openModeBtn").addEventListener("click", async () => {
  await chrome.runtime.sendMessage({ type: "ToggleOpenMode" });
  await LoadState();
});

document.getElementById("openDictBtn").addEventListener("click", async () => {
  if (document.getElementById("openDictBtn").disabled) {
    return;
  }
  await chrome.runtime.sendMessage({ type: "ToggleOpenDict" });
  await LoadState();
});

document.getElementById("targetLang").addEventListener("change", async (event) => {
  await chrome.runtime.sendMessage({ type: "SetTargetLang", targetLang: event.target.value });
});

document.getElementById("engineSelect").addEventListener("change", async (event) => {
  const result = await chrome.runtime.sendMessage({ type: "SetEngine", engine: event.target.value });
  await LoadState();
  if (result && result.available === false) {
    SetStatus(Text("popupLocalNotReady", "本地大模型还没有就绪，当前引擎没有改。"), "warn");
  }
});

document.getElementById("replacePageBtn").addEventListener("click", async () => {
  SetStatus(Text("popupReplacing", "正在替换网页文字..."));
  const result = await chrome.runtime.sendMessage({ type: "ReplacePageText" });
  SetStatus((result && result.notice) || (result && result.ok ? Text("popupReplaced", "网页文字已替换") : Text("popupReplaceFailed", "网页文字替换没有完成。")), result && result.ok ? "ok" : "warn");
});

document.getElementById("restorePageBtn").addEventListener("click", async () => {
  await chrome.runtime.sendMessage({ type: "RestorePageText" });
  SetStatus(Text("popupRestored", "网页文字已恢复"), "ok");
});

LoadBundledPack("zh").then(() => LoadState());
