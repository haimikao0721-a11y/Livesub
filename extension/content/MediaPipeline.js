let mediaPipelineEnabled = false;
let mediaClockTimer = 0;
let captionCues = [];
let captionReady = false;
let activeMedia = null;
let lastMediaKey = "";
let mediaWatchObserver = null;
let mediaWatchTimer = 0;

function FindPageMedia() {
  const nodes = Array.from(document.querySelectorAll("video, audio"));
  const visible = nodes.filter((node) => {
    const rect = node.getBoundingClientRect();
    return rect.width > 40 && rect.height > 20;
  });
  return visible[0] || nodes[0] || null;
}

function MediaKeyOf(media) {
  if (!media) {
    return location.href;
  }
  return media.currentSrc || media.src || location.href;
}

function CollectCaptionCues(media) {
  const cues = [];
  if (!media || !media.textTracks) {
    return cues;
  }
  for (let index = 0; index < media.textTracks.length; index += 1) {
    const track = media.textTracks[index];
    if (track.kind && track.kind !== "subtitles" && track.kind !== "captions") {
      continue;
    }
    track.mode = "hidden";
    const trackCues = track.cues || [];
    for (let cueIndex = 0; cueIndex < trackCues.length; cueIndex += 1) {
      const cue = trackCues[cueIndex];
      const text = String(cue.text || "").replace(/<[^>]+>/g, "").trim();
      if (!text) {
        continue;
      }
      cues.push({
        startMs: Math.round((cue.startTime || 0) * 1000),
        endMs: Math.round((cue.endTime || 0) * 1000),
        sourceText: text,
      });
    }
  }
  return cues;
}

function FindCueAt(cues, timeMs) {
  return cues.find((cue) => timeMs >= cue.startMs && timeMs < cue.endMs) || null;
}

function ShowTimedCue(cue) {
  EnsureUi();
  if (!cue) {
    return;
  }
  clearTimeout(hideTimer);
  if (bilingual) {
    subtitleLayer.textContent = `${cue.sourceText}\n${cue.translatedText || cue.sourceText}`;
  } else {
    subtitleLayer.textContent = cue.translatedText || cue.sourceText;
  }
}

async function TranslateCaptionTrack(media) {
  const sourceCues = CollectCaptionCues(media);
  if (sourceCues.length === 0) {
    captionCues = [];
    captionReady = false;
    return false;
  }
  const mediaKey = MediaKeyOf(media);
  const result = await chrome.runtime.sendMessage({
    type: "TranslateCaptions",
    mediaUrl: mediaKey,
    mediaKey,
    sourceLang: "auto",
    cues: sourceCues,
  });
  if (!result || !result.ok || !Array.isArray(result.cues)) {
    captionReady = false;
    return false;
  }
  captionCues = result.cues;
  captionReady = captionCues.length > 0;
  lastMediaKey = mediaKey;
  return captionReady;
}

async function RequestAudioPrefetch(media) {
  const mediaUrl = MediaKeyOf(media);
  if (!mediaUrl) {
    return;
  }
  let mediaBase64 = "";
  if (mediaUrl.startsWith("blob:") || mediaUrl.startsWith("http://") || mediaUrl.startsWith("https://")) {
    try {
      const response = await fetch(mediaUrl);
      if (response.ok) {
        const buffer = await response.arrayBuffer();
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
  await chrome.runtime.sendMessage({
    type: "PrefetchMedia",
    mediaUrl,
    mediaKey: mediaUrl,
    mediaBase64,
  });
}

async function SyncMediaSubtitle() {
  if (!mediaPipelineEnabled) {
    return;
  }
  activeMedia = FindPageMedia();
  if (!activeMedia) {
    return;
  }
  const mediaKey = MediaKeyOf(activeMedia);
  const timeMs = Math.round((activeMedia.currentTime || 0) * 1000);
  chrome.runtime.sendMessage({
    type: "MediaClock",
    mediaUrl: mediaKey,
    mediaKey,
    currentMs: timeMs,
  });
  if (captionReady && lastMediaKey === mediaKey) {
    const cue = FindCueAt(captionCues, timeMs);
    if (cue) {
      ShowTimedCue(cue);
      return;
    }
  }
  const cached = await chrome.runtime.sendMessage({
    type: "LoadTimedCues",
    mediaUrl: mediaKey,
    mediaKey,
    startMs: timeMs,
    endMs: timeMs + 1,
  });
  if (cached && cached.ok && cached.cues && cached.cues.length > 0) {
    ShowTimedCue(cached.cues[cached.cues.length - 1]);
  }
}

function StopMediaClock() {
  clearInterval(mediaClockTimer);
  mediaClockTimer = 0;
}

function WatchPageMedia() {
  if (mediaWatchObserver || !document.documentElement) {
    return;
  }
  mediaWatchObserver = new MutationObserver((records) => {
    if (!mediaPipelineEnabled) {
      return;
    }
    const found = records.some((record) =>
      Array.from(record.addedNodes).some((node) => {
        if (!node || node.nodeType !== 1) {
          return false;
        }
        return node.tagName === "VIDEO" || node.tagName === "AUDIO" || (node.querySelector && node.querySelector("video, audio"));
      })
    );
    if (!found) {
      return;
    }
    clearTimeout(mediaWatchTimer);
    mediaWatchTimer = setTimeout(() => {
      if (FindPageMedia()) {
        chrome.runtime.sendMessage({ type: "MediaAppeared" });
        StartMediaPipeline();
      }
    }, 300);
  });
  mediaWatchObserver.observe(document.documentElement, { childList: true, subtree: true });
}

async function StartMediaPipeline() {
  mediaPipelineEnabled = true;
  WatchPageMedia();
  activeMedia = FindPageMedia();
  captionReady = false;
  captionCues = [];
  if (!activeMedia) {
    StopMediaClock();
    return;
  }
  await TranslateCaptionTrack(activeMedia);
  RequestAudioPrefetch(activeMedia);
  StopMediaClock();
  mediaClockTimer = setInterval(() => {
    SyncMediaSubtitle();
  }, 500);
  SyncMediaSubtitle();
}

function StopMediaPipeline() {
  mediaPipelineEnabled = false;
  captionReady = false;
  captionCues = [];
  StopMediaClock();
  clearTimeout(mediaWatchTimer);
  if (mediaWatchObserver) {
    mediaWatchObserver.disconnect();
    mediaWatchObserver = null;
  }
}

function HasCaptionTrack() {
  return captionReady;
}
