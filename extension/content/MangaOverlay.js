let mangaCovers = [];
let mangaDoneKeys = new Set();
let mangaTimer = 0;
let mangaPending = false;

function FindVisibleImages() {
  return Array.from(document.images)
    .filter((img) => {
      const rect = img.getBoundingClientRect();
      return img.complete && img.naturalWidth > 120 && img.naturalHeight > 120 && rect.width > 120 && rect.height > 120 && rect.bottom > 0 && rect.top < window.innerHeight;
    })
    .sort((left, right) => {
      const leftRect = left.getBoundingClientRect();
      const rightRect = right.getBoundingClientRect();
      return rightRect.width * rightRect.height - leftRect.width * leftRect.height;
    });
}

function PageKeyOf(img) {
  return `${img.currentSrc || img.src}|${img.naturalWidth}x${img.naturalHeight}`;
}

async function ImageToBase64(img) {
  try {
    const canvas = document.createElement("canvas");
    canvas.width = img.naturalWidth || img.width;
    canvas.height = img.naturalHeight || img.height;
    const ctx = canvas.getContext("2d");
    ctx.drawImage(img, 0, 0);
    return {
      imageBase64: canvas.toDataURL("image/png").split(",")[1],
      mimeType: "image/png",
    };
  } catch (error) {
    const imageUrl = img.currentSrc || img.src || "";
    if (!/^https?:/i.test(imageUrl) && !imageUrl.startsWith("blob:") && !imageUrl.startsWith("data:")) {
      throw error;
    }
    const fetched = await chrome.runtime.sendMessage({ type: "FetchImage", url: imageUrl });
    if (!fetched || !fetched.ok || !fetched.imageBase64) {
      throw error;
    }
    return {
      imageBase64: fetched.imageBase64,
      mimeType: fetched.mimeType || "image/jpeg",
    };
  }
}

function PlaceMangaCover(cover, img, block) {
  const rect = img.getBoundingClientRect();
  const width = Math.max(56, block.w * rect.width + 10);
  const height = Math.max(24, block.h * rect.height + 8);
  cover.style.left = `${rect.left + block.x * rect.width - 5}px`;
  cover.style.top = `${rect.top + block.y * rect.height - 4}px`;
  cover.style.width = `${width}px`;
  cover.style.minHeight = `${height}px`;
  cover.style.height = "auto";
  cover.style.fontSize = `${Math.max(11, Math.min(15, Math.floor(height * 0.38)))}px`;
}

function RefreshMangaCovers() {
  mangaCovers.forEach((item) => {
    if (!item.img.isConnected) {
      item.cover.remove();
      return;
    }
    PlaceMangaCover(item.cover, item.img, item.block);
  });
  mangaCovers = mangaCovers.filter((item) => item.cover.isConnected);
}

function ClearMangaCovers() {
  mangaCovers.forEach((item) => item.cover.remove());
  mangaCovers = [];
  document.querySelectorAll(".livesub-manga-cover").forEach((node) => node.remove());
}

function ScheduleManga() {
  if (!enabled) {
    return;
  }
  clearTimeout(mangaTimer);
  mangaTimer = setTimeout(() => {
    ProcessManga();
  }, 280);
}

async function ProcessManga() {
  if (!enabled) {
    return;
  }
  if (mangaBusy) {
    mangaPending = true;
    return;
  }
  const images = FindVisibleImages().filter((img) => !mangaDoneKeys.has(PageKeyOf(img)));
  if (images.length === 0) {
    RefreshMangaCovers();
    return;
  }
  mangaBusy = true;
  let showedNotice = false;
  try {
    const current = images[0];
    const next = images[1];
    for (const img of [current, next].filter(Boolean)) {
      const pageKey = PageKeyOf(img);
      let packed = null;
      try {
        packed = await ImageToBase64(img);
      } catch (error) {
        ShowPageStatus("这张图片读不出来，漫画文字没有覆盖。");
        showedNotice = true;
        continue;
      }
      const result = await chrome.runtime.sendMessage({
        type: "MangaPage",
        payload: {
          mediaUrl: location.href,
          mediaKey: location.href,
          pageKey,
          mimeType: packed.mimeType,
          imageBase64: packed.imageBase64,
          preferCache: true,
        },
      });
      mangaDoneKeys.add(pageKey);
      if (!result || !result.blocks || result.blocks.length === 0) {
        if (!showedNotice) {
          ShowPageStatus((result && result.notice) || "这张图没有识别到可翻译文字。");
          showedNotice = true;
        }
        continue;
      }
      result.blocks.forEach((block) => {
        const cover = document.createElement("div");
        cover.className = "livesub-manga-cover";
        cover.style.background = "#fff";
        cover.style.color = "#111";
        cover.textContent = block.translatedText || block.sourceText;
        PlaceMangaCover(cover, img, block);
        document.documentElement.appendChild(cover);
        mangaCovers.push({ cover, img, block });
      });
    }
  } catch (error) {
    ShowPageStatus("漫画识别没有完成，你可以稍后重试。");
    console.warn("LiveSub manga failed", error);
  } finally {
    mangaBusy = false;
    if (mangaPending) {
      mangaPending = false;
      ScheduleManga();
    }
  }
}
