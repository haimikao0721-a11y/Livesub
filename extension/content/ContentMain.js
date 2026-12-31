const livesubTopFrame = window.top === window;

chrome.runtime.onMessage.addListener((message, sender, sendResponse) => {
  if (livesubTopFrame) {
    EnsureUi();
  }
  if (message.type === "Ping") {
    sendResponse({ ok: true });
    return;
  }
  if (message.type === "QueryMedia") {
    sendResponse({ hasMedia: !!FindPageMedia() });
    return;
  }
  if (message.type === "SetEnabled") {
    enabled = !!message.enabled;
    bilingual = !!message.bilingual;
    if (toggleBtn) {
      toggleBtn.textContent = enabled ? "LiveSub 开" : "LiveSub";
    }
    if (enabled) {
      mangaDoneKeys = new Set();
      ProcessManga();
      if (livesubTopFrame) {
        StartMediaPipeline();
      }
    } else {
      if (subtitleLayer) {
        subtitleLayer.textContent = "";
      }
      ClearMangaCovers();
      mangaDoneKeys = new Set();
      if (livesubTopFrame) {
        StopMediaPipeline();
      }
    }
    sendResponse({ ok: true, hasMedia: !!FindPageMedia() });
    return;
  }
  if (message.type === "SubtitleResult") {
    if (!livesubTopFrame) {
      return;
    }
    bilingual = !!message.bilingual;
    if (!HasCaptionTrack()) {
      ShowSubtitle(message.result);
    }
    return;
  }
  if (message.type === "ClearOverlay") {
    if (subtitleLayer) {
      subtitleLayer.textContent = "";
    }
    ClearMangaCovers();
    mangaDoneKeys = new Set();
    RestorePageText();
    return;
  }
  if (message.type === "ReplacePageText") {
    if (!livesubTopFrame) {
      sendResponse({ ok: false, notice: "当前框架不替换文字。" });
      return;
    }
    ReplacePageText().then((result) => sendResponse(result));
    return true;
  }
  if (message.type === "RestorePageText") {
    if (livesubTopFrame) {
      RestorePageText();
    }
    sendResponse({ ok: true });
  }
});

window.addEventListener(
  "scroll",
  () => {
    if (!enabled) {
      return;
    }
    RefreshMangaCovers();
    ScheduleManga();
  },
  { passive: true }
);

window.addEventListener("resize", () => {
  if (enabled) {
    RefreshMangaCovers();
  }
});

document.addEventListener(
  "load",
  (event) => {
    if (enabled && event.target && event.target.tagName === "IMG") {
      ScheduleManga();
    }
  },
  true
);

if (livesubTopFrame) {
  EnsureUi();
}
chrome.runtime.sendMessage({ type: "GetState" }, (state) => {
  if (!state || !state.enabled) {
    return;
  }
  enabled = true;
  bilingual = !!state.bilingual;
  if (toggleBtn) {
    toggleBtn.textContent = "LiveSub 开";
  }
  ProcessManga();
  if (livesubTopFrame) {
    StartMediaPipeline();
  }
});
