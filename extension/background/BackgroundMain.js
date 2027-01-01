const DEFAULT_PORT = 17890;

let enabled = false;
let bilingual = false;
let targetLang = "zh";
let runtimeInfo = { port: DEFAULT_PORT, token: "" };
let captureTabId = 0;
let mediaStream = null;
let recorder = null;
let chunkStart = 0;
let mediaClock = { mediaKey: "", mediaUrl: "", currentMs: 0 };
let captureStarted = false;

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

function BytesToBase64(bytes) {
  let binary = "";
  const chunk = 0x8000;
  for (let index = 0; index < bytes.length; index += chunk) {
    binary += String.fromCharCode.apply(null, bytes.subarray(index, index + chunk));
  }
  return btoa(binary);
}

async function EnsureTabScripts(tabId) {
  try {
    const ping = await chrome.tabs.sendMessage(tabId, { type: "Ping" });
    if (ping && ping.ok) {
      return true;
    }
  } catch (error) {
    // The page may have been opened before the extension was loaded.
  }
  try {
    await chrome.scripting.insertCSS({
      target: { tabId },
      files: ["content/OverlayStyle.css"],
    });
    await chrome.scripting.executeScript({
      target: { tabId },
      files: [
        "content/OverlayUi.js",
        "content/MangaOverlay.js",
        "content/PageTextReplace.js",
        "content/MediaPipeline.js",
        "content/ContentMain.js",
      ],
    });
    return true;
  } catch (error) {
    return false;
  }
}

async function SendTabMessage(tabId, payload) {
  try {
    return await chrome.tabs.sendMessage(tabId, payload);
  } catch (error) {
    const ready = await EnsureTabScripts(tabId);
    if (!ready) {
      return null;
    }
    try {
      return await chrome.tabs.sendMessage(tabId, payload);
    } catch (retryError) {
      return null;
    }
  }
}

async function StartCapture(tabId) {
  if (captureStarted) {
    return;
  }
  await EnsureOffscreen();
  const streamId = await chrome.tabCapture.getMediaStreamId({ targetTabId: tabId });
  await SendRuntimeMessage({ type: "StartOffscreen", streamId });
  captureStarted = true;
}

async function StopCapture() {
  captureStarted = false;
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
  const tabState = await SendTabMessage(tab.id, { type: "SetEnabled", enabled, bilingual, targetLang });
  if (enabled) {
    chunkStart = 0;
    if (tabState && tabState.hasMedia) {
      await StartCapture(tab.id);
    }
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
      let uiLang = "zh";
      let languages = null;
      if (connected) {
        const boot = await Api("/v1/bootstrap");
        openMode = !!(boot.settings && boot.settings.openMode);
        openDict = !(boot.settings && boot.settings.openDict === false);
        translateProvider = (boot.settings && boot.settings.translateProvider) || "deepseek";
        localLlmAvailable = !!(boot.localLlm && boot.localLlm.available);
        localLlmModel = (boot.localLlm && boot.localLlm.model) || "";
        uiLang = (boot.settings && boot.settings.uiLang) || "zh";
        languages = boot.languages || null;
        if (boot.settings && boot.settings.targetLang) {
          targetLang = boot.settings.targetLang;
        }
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
        uiLang,
        languages,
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
      const settings = { translateProvider: engine, mangaProvider: engine, openMode: false };
      if (engine === "deepseek" || engine === "demo" || engine === "local") {
        settings.asrProvider = engine;
      }
      await Api("/v1/settings", settings);
      sendResponse({ engine, available: true, openMode: false });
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
      let mediaKey = message.mediaKey || "";
      let startMs = message.startMs;
      let endMs = message.endMs;
      if (message.prefetch) {
        mediaUrl = message.mediaUrl || mediaClock.mediaUrl || mediaUrl;
        mediaKey = message.mediaKey || mediaClock.mediaKey || mediaUrl;
      } else if (mediaClock.mediaKey) {
        mediaUrl = mediaClock.mediaUrl || mediaClock.mediaKey;
        mediaKey = mediaClock.mediaKey;
        const durationMs = Math.max(0, (message.endMs || 0) - (message.startMs || 0));
        endMs = mediaClock.currentMs;
        startMs = Math.max(0, endMs - durationMs);
      } else if (captureTabId) {
        try {
          const captureTab = await chrome.tabs.get(captureTabId);
          mediaUrl = captureTab.url || mediaUrl;
        } catch (error) {
          mediaUrl = message.mediaUrl;
        }
      }
      const result = await Api("/v1/video/chunk", {
        mediaUrl,
        mediaKey: mediaKey || mediaUrl,
        startMs,
        endMs,
        wavBase64: message.wavBase64,
        preferCache: true,
      });
      if (captureTabId) {
        await SendTabMessage(captureTabId, { type: "SubtitleResult", result, bilingual });
      }
      sendResponse(result);
      return;
    }
    if (message.type === "MediaClock") {
      mediaClock = {
        mediaKey: message.mediaKey || message.mediaUrl || "",
        mediaUrl: message.mediaUrl || "",
        currentMs: message.currentMs || 0,
      };
      sendResponse({ ok: true });
      return;
    }
    if (message.type === "TranslateCaptions") {
      await LoadRuntime();
      const result = await Api("/v1/video/captions", {
        mediaUrl: message.mediaUrl,
        mediaKey: message.mediaKey,
        sourceLang: message.sourceLang || "auto",
        cues: message.cues || [],
      });
      sendResponse(result);
      return;
    }
    if (message.type === "LoadTimedCues") {
      await LoadRuntime();
      const result = await Api("/v1/video/cues", {
        mediaUrl: message.mediaUrl,
        mediaKey: message.mediaKey,
        startMs: message.startMs || 0,
        endMs: message.endMs || 0,
      });
      sendResponse(result);
      return;
    }
    if (message.type === "PrefetchMedia") {
      await LoadSession();
      if (!enabled) {
        sendResponse({ ok: false });
        return;
      }
      await EnsureOffscreen();
      let mediaBase64 = message.mediaBase64 || "";
      if (!mediaBase64 && message.mediaUrl && /^https?:/i.test(message.mediaUrl)) {
        try {
          const mediaResponse = await fetch(message.mediaUrl);
          if (mediaResponse.ok) {
            const buffer = await mediaResponse.arrayBuffer();
            if (buffer.byteLength > 0 && buffer.byteLength < 12 * 1024 * 1024) {
              const bytes = new Uint8Array(buffer);
              let binary = "";
              for (let index = 0; index < bytes.length; index += 1) {
                binary += String.fromCharCode(bytes[index]);
              }
              mediaBase64 = btoa(binary);
            }
          }
        } catch (error) {
          mediaBase64 = "";
        }
      }
      if (!mediaBase64) {
        sendResponse({ ok: false, notice: "当前页面拿不到完整视频文件，已改用页内采集。" });
        return;
      }
      const result = await SendRuntimeMessage({
        type: "PrefetchMedia",
        mediaUrl: message.mediaUrl,
        mediaKey: message.mediaKey,
        mediaBase64,
      });
      sendResponse(result || { ok: true });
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
    if (message.type === "FetchImage") {
      try {
        const imageResponse = await fetch(message.url);
        if (!imageResponse.ok) {
          sendResponse({ ok: false });
          return;
        }
        const buffer = await imageResponse.arrayBuffer();
        if (buffer.byteLength === 0 || buffer.byteLength > 8 * 1024 * 1024) {
          sendResponse({ ok: false });
          return;
        }
        sendResponse({
          ok: true,
          mimeType: imageResponse.headers.get("content-type") || "image/jpeg",
          imageBase64: BytesToBase64(new Uint8Array(buffer)),
        });
      } catch (error) {
        sendResponse({ ok: false });
      }
      return;
    }
    if (message.type === "MediaAppeared") {
      await LoadSession();
      if (enabled && sender.tab && sender.tab.id) {
        captureTabId = sender.tab.id;
        await chrome.storage.local.set({ livesubCaptureTabId: captureTabId });
        await StartCapture(captureTabId);
      }
      sendResponse({ ok: true });
      return;
    }
    if (message.type === "ReplacePageText") {
      await LoadRuntime();
      const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
      if (!tab || !tab.id) {
        sendResponse({ ok: false, notice: "没有找到当前页面。" });
        return;
      }
      const result = await SendTabMessage(tab.id, { type: "ReplacePageText" });
      sendResponse(result || { ok: false, notice: "当前页面没有接上 LiveSub，请刷新后再试。" });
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
  await LoadSession();
  await LoadRuntime();
  if (command === "toggle-livesub") {
    await ToggleForActiveTab();
  }
  if (command === "toggle-bilingual") {
    bilingual = !bilingual;
    await chrome.storage.local.set({ bilingual });
    const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
    if (tab && tab.id) {
      await SendTabMessage(tab.id, { type: "SetEnabled", enabled, bilingual, targetLang });
    }
  }
});
