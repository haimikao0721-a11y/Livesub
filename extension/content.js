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
  }, 3500);
}

function ClearMangaCovers() {
  document.querySelectorAll(".livesub-manga-cover").forEach((node) => node.remove());
}

function FindVisibleImages() {
  return Array.from(document.images).filter((img) => {
    const rect = img.getBoundingClientRect();
    return img.complete && img.naturalWidth > 120 && img.naturalHeight > 120 && rect.width > 120 && rect.height > 120 && rect.bottom > 0 && rect.top < window.innerHeight;
  });
}

async function ImageToBase64(img) {
  const canvas = document.createElement("canvas");
  canvas.width = img.naturalWidth || img.width;
  canvas.height = img.naturalHeight || img.height;
  const ctx = canvas.getContext("2d");
  ctx.drawImage(img, 0, 0);
  return canvas.toDataURL("image/png").split(",")[1];
}

async function ProcessManga() {
  if (!enabled || mangaBusy) {
    return;
  }
  const images = FindVisibleImages();
  if (images.length === 0) {
    return;
  }
  mangaBusy = true;
  try {
    ClearMangaCovers();
    const current = images[0];
    const next = images[1];
    for (const img of [current, next].filter(Boolean)) {
      const imageBase64 = await ImageToBase64(img);
      const pageKey = `${img.currentSrc || img.src}|${img.naturalWidth}x${img.naturalHeight}`;
      const result = await chrome.runtime.sendMessage({
        type: "MangaPage",
        payload: {
          mediaUrl: location.href,
          mediaKey: location.href,
          pageKey,
          mimeType: "image/png",
          imageBase64,
          preferCache: true,
        },
      });
      if (!result || !result.blocks) {
        continue;
      }
      const rect = img.getBoundingClientRect();
      result.blocks.forEach((block) => {
        const cover = document.createElement("div");
        cover.className = "livesub-manga-cover";
        cover.style.left = `${window.scrollX + rect.left + block.x * rect.width}px`;
        cover.style.top = `${window.scrollY + rect.top + block.y * rect.height}px`;
        cover.style.width = `${Math.max(24, block.w * rect.width)}px`;
        cover.style.height = `${Math.max(18, block.h * rect.height)}px`;
        cover.style.background = "rgba(255,255,255,0.92)";
        cover.style.color = "#111";
        cover.style.fontSize = "14px";
        cover.textContent = block.translatedText || block.sourceText;
        document.body.appendChild(cover);
      });
    }
  } catch (error) {
    console.warn("LiveSub manga failed", error);
  } finally {
    mangaBusy = false;
  }
}

chrome.runtime.onMessage.addListener((message) => {
  EnsureUi();
  if (message.type === "SetEnabled") {
    enabled = !!message.enabled;
    bilingual = !!message.bilingual;
    toggleBtn.textContent = enabled ? "LiveSub 开" : "LiveSub";
    if (enabled) {
      ProcessManga();
    } else {
      subtitleLayer.textContent = "";
      ClearMangaCovers();
    }
  }
  if (message.type === "SubtitleResult") {
    bilingual = !!message.bilingual;
    ShowSubtitle(message.result);
  }
  if (message.type === "ClearOverlay") {
    subtitleLayer.textContent = "";
    ClearMangaCovers();
  }
});

window.addEventListener("scroll", () => {
  if (enabled) {
    ProcessManga();
  }
});

EnsureUi();
