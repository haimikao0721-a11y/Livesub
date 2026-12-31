chrome.runtime.onMessage.addListener((message) => {
  EnsureUi();
  if (message.type === "SetEnabled") {
    enabled = !!message.enabled;
    bilingual = !!message.bilingual;
    toggleBtn.textContent = enabled ? "LiveSub 开" : "LiveSub";
    if (enabled) {
      ProcessManga();
      StartMediaPipeline();
    } else {
      subtitleLayer.textContent = "";
      ClearMangaCovers();
      StopMediaPipeline();
    }
  }
  if (message.type === "SubtitleResult") {
    bilingual = !!message.bilingual;
    if (!HasCaptionTrack()) {
      ShowSubtitle(message.result);
    }
  }
  if (message.type === "ClearOverlay") {
    subtitleLayer.textContent = "";
    ClearMangaCovers();
    RestorePageText();
  }
  if (message.type === "ReplacePageText") {
    ReplacePageText();
  }
  if (message.type === "RestorePageText") {
    RestorePageText();
  }
});

window.addEventListener("scroll", () => {
  if (enabled) {
    ProcessManga();
  }
});

EnsureUi();
chrome.runtime.sendMessage({ type: "GetState" }, (state) => {
  if (!state || !state.enabled) {
    return;
  }
  enabled = true;
  bilingual = !!state.bilingual;
  toggleBtn.textContent = "LiveSub 开";
  StartMediaPipeline();
});
