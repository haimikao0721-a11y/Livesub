async function LoadState() {
  const stored = await chrome.storage.local.get(["livesubPort", "livesubToken"]);
  document.getElementById("portInput").value = stored.livesubPort || 17890;
  document.getElementById("tokenInput").value = stored.livesubToken || "";
  const state = await chrome.runtime.sendMessage({ type: "GetState" });
  const status = document.getElementById("status");
  const toggleBtn = document.getElementById("toggleBtn");
  if (!state || !state.connected) {
    status.textContent = "未连接到本机 LiveSub，请先启动桌面程序并保存令牌。";
    return;
  }
  const engineSelect = document.getElementById("engineSelect");
  const selectedEngine = engineSelect.querySelector("option[value='" + (state.translateProvider || "deepseek") + "']");
  const engineName = state.translateProvider === "local" ? "本地大模型" : state.translateProvider === "demo" ? "演示模式" : (selectedEngine ? selectedEngine.textContent : state.translateProvider);
  if (state.openMode) {
    status.textContent = (state.enabled ? "实时翻译已开启" : "本机服务已连接") + "。当前使用本地机器翻译。";
  } else {
    status.textContent = (state.enabled ? "实时翻译已开启" : "本机服务已连接") + "。当前引擎：" + engineName;
  }
  toggleBtn.textContent = state.enabled ? "关闭实时翻译" : "开启实时翻译";
  document.getElementById("targetLang").value = state.targetLang || "zh";
  document.getElementById("openModeBtn").textContent = state.openMode ? "关闭宽松模式" : "开启宽松模式";
  document.getElementById("openDictBtn").textContent = state.openDict ? "关闭内置词典" : "开启内置词典";
  document.getElementById("engineSelect").value = state.translateProvider || "deepseek";
  const localStatus = document.getElementById("localLlmStatus");
  if (state.localLlmAvailable) {
    localStatus.textContent = "已检测到本地大模型" + (state.localLlmModel ? "：" + state.localLlmModel : "");
  } else {
    localStatus.textContent = "未检测到本地大模型。电脑带得动时再安装，默认不打包。";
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
    document.getElementById("status").textContent = "本地大模型还没有就绪，当前引擎没有改。";
  }
});

document.getElementById("replacePageBtn").addEventListener("click", async () => {
  const status = document.getElementById("status");
  status.textContent = "正在替换网页文字...";
  const result = await chrome.runtime.sendMessage({ type: "ReplacePageText" });
  status.textContent = (result && result.notice) || (result && result.ok ? "网页文字已替换" : "网页文字替换没有完成。");
});

document.getElementById("restorePageBtn").addEventListener("click", async () => {
  await chrome.runtime.sendMessage({ type: "RestorePageText" });
});

LoadState();
