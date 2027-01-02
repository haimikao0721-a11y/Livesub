let enabled = false;
let bilingual = false;
let subtitleLayer = null;
let toggleBtn = null;
let hideTimer = 0;
let mangaBusy = false;

function EnsureUi() {
  if (!subtitleLayer) {
    subtitleLayer = document.createElement("div");
    subtitleLayer.id = "livesub-subtitle-layer";
    document.documentElement.appendChild(subtitleLayer);
  }
  if (!toggleBtn) {
    toggleBtn = document.createElement("button");
    toggleBtn.id = "livesub-toggle-btn";
    toggleBtn.textContent = "LiveSub";
    toggleBtn.addEventListener("click", () => {
      chrome.runtime.sendMessage({ type: "Toggle" });
    });
    document.documentElement.appendChild(toggleBtn);
  }
}

function ApplyStyle(settings) {
  if (!subtitleLayer || !settings || !settings.overlay) {
    return;
  }
  const overlay = settings.overlay;
  subtitleLayer.style.bottom = `${overlay.bottomOffset || 48}px`;
  subtitleLayer.style.fontSize = `${overlay.fontSize || 28}px`;
  subtitleLayer.style.color = overlay.fontColor || "#FFFFFF";
  subtitleLayer.style.textShadow = `0 0 4px ${overlay.outlineColor || "#000"}, 0 0 8px ${overlay.outlineColor || "#000"}`;
  subtitleLayer.style.background = overlay.backgroundOpacity
    ? `rgba(0,0,0,${overlay.backgroundOpacity})`
    : "transparent";
}

function ShowSubtitle(result) {
  EnsureUi();
  if (!result || !result.ok || !result.cues || result.cues.length === 0) {
    subtitleLayer.textContent = result && result.notice ? result.notice : "";
    return;
  }
  ApplyStyle(result.settings);
  const lines = result.cues.slice(-2).map((cue) => {
    if (bilingual) {
      return `${cue.sourceText}\n${cue.translatedText}`;
    }
    return cue.translatedText || cue.sourceText;
  });
  subtitleLayer.textContent = lines.join("\n");
  clearTimeout(hideTimer);
  hideTimer = setTimeout(() => {
    if (subtitleLayer) {
      subtitleLayer.textContent = "";
    }
  }, 8000);
}

function ClearMangaCovers() {
  document.querySelectorAll(".livesub-manga-cover").forEach((node) => node.remove());
}
