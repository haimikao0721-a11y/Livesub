const DEFAULT_PORT = 17890;

let enabled = false;
let bilingual = false;
let targetLang = "zh";
let runtimeInfo = { port: DEFAULT_PORT, token: "" };
let captureTabId = 0;
let mediaStream = null;
let recorder = null;
let chunkStart = 0;

async function LoadSession() {
  const stored = await chrome.storage.local.get(["livesubEnabled", "livesubCaptureTabId", "bilingual", "targetLang"]);
  enabled = !!stored.livesubEnabled;
  captureTabId = stored.livesubCaptureTabId || 0;
  bilingual = !!stored.bilingual;
  targetLang = stored.targetLang || targetLang;
}

async function LoadRuntime() {
  const stored = await chrome.storage.local.get(["livesubPort", "livesubToken", "targetLang", "bilingual"]);
  runtimeInfo.port = stored.livesubPort || DEFAULT_PORT;
  runtimeInfo.token = stored.livesubToken || "";
  targetLang = stored.targetLang || "zh";
  bilingual = !!stored.bilingual;
  try {
    const health = await fetch(`http://127.0.0.1:${runtimeInfo.port}/health`);
    if (!health.ok) {
      return false;
    }
    if (!runtimeInfo.token) {
      return false;
    }
    const boot = await fetch(`http://127.0.0.1:${runtimeInfo.port}/v1/bootstrap`, {
      headers: { "X-LiveSub-Token": runtimeInfo.token },
    });
    return boot.ok;
  } catch (error) {
    return false;
  }
}

async function Api(path, body) {
  const response = await fetch(`http://127.0.0.1:${runtimeInfo.port}${path}`, {
    method: body ? "POST" : "GET",
    headers: {
      "Content-Type": "application/json",
      "X-LiveSub-Token": runtimeInfo.token,
    },
    body: body ? JSON.stringify(body) : undefined,
  });
  return response.json();
}

async function EnsureOffscreen() {
  const contexts = await chrome.runtime.getContexts({ contextTypes: ["OFFSCREEN_DOCUMENT"] });
  if (contexts.length > 0) {
    return;
  }
  await chrome.offscreen.createDocument({
    url: "offscreen/OffscreenView.html",
    reasons: ["USER_MEDIA"],
    justification: "Capture tab audio for live subtitles",
  });
}

async function SendRuntimeMessage(payload) {
  for (let attempt = 0; attempt < 5; attempt += 1) {
    try {
      return await chrome.runtime.sendMessage(payload);
    } catch (error) {
      await new Promise((resolve) => setTimeout(resolve, 150));
    }
  }
  return null;
}

async function SendTabMessage(tabId, payload) {
  try {
    return await chrome.tabs.sendMessage(tabId, payload);
  } catch (error) {
    return null;
  }
}

async function StartCapture(tabId) {
  await EnsureOffscreen();
  const streamId = await chrome.tabCapture.getMediaStreamId({ targetTabId: tabId });
  await SendRuntimeMessage({ type: "StartOffscreen", streamId });
}

async function StopCapture() {
  await SendRuntimeMessage({ type: "StopOffscreen" });
}

async function ToggleForActiveTab() {
  const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
  if (!tab || !tab.id) {
    return;
  }
  enabled = !enabled;
  captureTabId = enabled ? tab.id : 0;
  await chrome.storage.local.set({ livesubEnabled: enabled, livesubCaptureTabId: captureTabId });
  await SendTabMessage(tab.id, { type: "SetEnabled", enabled, bilingual, targetLang });
  if (enabled) {
    chunkStart = 0;
    await StartCapture(tab.id);
  } else {
    await StopCapture();
    await SendTabMessage(tab.id, { type: "ClearOverlay" });
  }
}

chrome.runtime.onMessage.addListener((message, sender, sendResponse) => {
  (async () => {
    if (message.type === "SaveConnection") {
      runtimeInfo.port = message.port || DEFAULT_PORT;
      runtimeInfo.token = message.token || "";
      await chrome.storage.local.set({ livesubPort: runtimeInfo.port, livesubToken: runtimeInfo.token });
      sendResponse({ ok: true });
      return;
    }
    if (message.type === "GetState") {
      await LoadSession();
      const connected = await LoadRuntime();
      let openMode = false;
      let openDict = true;
      let translateProvider = "deepseek";
      let localLlmAvailable = false;
      let localLlmModel = "";
      if (connected) {
        const boot = await Api("/v1/bootstrap");
        openMode = !!(boot.settings && boot.settings.openMode);
        openDict = !(boot.settings && boot.settings.openDict === false);
        translateProvider = (boot.settings && boot.settings.translateProvider) || "deepseek";
        localLlmAvailable = !!(boot.localLlm && boot.localLlm.available);
        localLlmModel = (boot.localLlm && boot.localLlm.model) || "";
      }
      sendResponse({
        connected,
        enabled,
        bilingual,
        targetLang,
        openMode,
        openDict,
        translateProvider,
        localLlmAvailable,
        localLlmModel,
      });
      return;
    }
    if (message.type === "Toggle") {
      await LoadRuntime();
      await ToggleForActiveTab();
      sendResponse({ enabled });
      return;
    }
    if (message.type === "ToggleBilingual") {
      bilingual = !bilingual;
      await chrome.storage.local.set({ bilingual });
      const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
      if (tab && tab.id) {
        await SendTabMessage(tab.id, { type: "SetEnabled", enabled, bilingual, targetLang });
      }
      sendResponse({ bilingual });
      return;
    }
    if (message.type === "ToggleOpenMode") {
      await LoadRuntime();
      const boot = await Api("/v1/bootstrap");
      const openMode = !(boot.settings && boot.settings.openMode);
      await Api("/v1/settings", { openMode });
      sendResponse({ openMode });
      return;
    }
    if (message.type === "ToggleOpenDict") {
      await LoadRuntime();
      const boot = await Api("/v1/bootstrap");
      const openDict = boot.settings && boot.settings.openDict === false;
      await Api("/v1/settings", { openDict });
      sendResponse({ openDict });
      return;
    }
    if (message.type === "SetEngine") {
      await LoadRuntime();
      const engine = message.engine || "deepseek";
      if (engine === "local") {
        const boot = await Api("/v1/bootstrap");
        if (!(boot.localLlm && boot.localLlm.available)) {
          sendResponse({ engine: (boot.settings && boot.settings.translateProvider) || "deepseek", available: false });
          return;
        }
      }
      await Api("/v1/settings", { translateProvider: engine, mangaProvider: engine });
      sendResponse({ engine, available: true });
      return;
    }
    if (message.type === "SetTargetLang") {
      targetLang = message.targetLang;
      await chrome.storage.local.set({ targetLang });
      if (runtimeInfo.token) {
        await Api("/v1/settings", { targetLang });
      }
      sendResponse({ targetLang });
      return;
    }
    if (message.type === "AudioChunk") {
      await LoadSession();
      if (!enabled) {
        sendResponse({ ok: false });
        return;
      }
      await LoadRuntime();
      let mediaUrl = message.mediaUrl;
      if (captureTabId) {
        try {
          const captureTab = await chrome.tabs.get(captureTabId);
          mediaUrl = captureTab.url || mediaUrl;
        } catch (error) {
          mediaUrl = message.mediaUrl;
        }
      }
      const result = await Api("/v1/video/chunk", {
        mediaUrl,
        startMs: message.startMs,
        endMs: message.endMs,
        wavBase64: message.wavBase64,
        preferCache: true,
      });
      if (captureTabId) {
        await SendTabMessage(captureTabId, { type: "SubtitleResult", result, bilingual });
      }
      sendResponse(result);
      return;
    }
    if (message.type === "TranslateBatch") {
      await LoadRuntime();
      const result = await Api("/v1/translate/batch", {
        texts: message.texts || [],
        sourceLang: message.sourceLang || "auto",
      });
      sendResponse(result);
      return;
    }
    if (message.type === "ReplacePageText") {
      await LoadRuntime();
      const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
      if (tab && tab.id) {
        await SendTabMessage(tab.id, { type: "ReplacePageText" });
      }
      sendResponse({ ok: true });
      return;
    }
    if (message.type === "RestorePageText") {
      const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
      if (tab && tab.id) {
        await SendTabMessage(tab.id, { type: "RestorePageText" });
      }
      sendResponse({ ok: true });
      return;
    }
    if (message.type === "MangaPage") {
      await LoadRuntime();
      const result = await Api("/v1/manga/page", message.payload);
      sendResponse(result);
      return;
    }
    if (message.type === "NeedToken") {
      sendResponse(runtimeInfo);
    }
  })();
  return true;
});

chrome.commands.onCommand.addListener(async (command) => {
  await LoadRuntime();
  if (command === "toggle-livesub") {
    await ToggleForActiveTab();
  }
  if (command === "toggle-bilingual") {
    bilingual = !bilingual;
    await chrome.storage.local.set({ bilingual });
  }
});
