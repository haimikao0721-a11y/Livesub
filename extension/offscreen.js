let mediaStream = null;
let mediaRecorder = null;
let startedAt = 0;

function BlobToBase64(blob) {
  return new Promise((resolve) => {
    const reader = new FileReader();
    reader.onloadend = () => {
      const text = String(reader.result || "");
      resolve(text.split(",")[1] || "");
    };
    reader.readAsDataURL(blob);
  });
}

async function StartOffscreen(streamId) {
  mediaStream = await navigator.mediaDevices.getUserMedia({
    audio: {
      mandatory: {
        chromeMediaSource: "tab",
        chromeMediaSourceId: streamId,
      },
    },
    video: false,
  });
  startedAt = Date.now();
  mediaRecorder = new MediaRecorder(mediaStream, { mimeType: "audio/webm" });
  mediaRecorder.ondataavailable = async (event) => {
    if (!event.data || event.data.size === 0) {
      return;
    }
    const wavBase64 = await BlobToBase64(event.data);
    const endMs = Date.now() - startedAt;
    const startMs = Math.max(0, endMs - 1500);
    try {
      await chrome.runtime.sendMessage({
        type: "AudioChunk",
        mediaUrl: "tab-audio",
        startMs,
        endMs,
        wavBase64,
      });
    } catch (error) {
      console.warn("LiveSub audio chunk failed", error);
    }
  };
  mediaRecorder.start(1500);
}

function StopOffscreen() {
  if (mediaRecorder && mediaRecorder.state !== "inactive") {
    mediaRecorder.stop();
  }
  if (mediaStream) {
    mediaStream.getTracks().forEach((track) => track.stop());
  }
  mediaRecorder = null;
  mediaStream = null;
}

chrome.runtime.onMessage.addListener((message) => {
  if (message.type === "StartOffscreen") {
    StartOffscreen(message.streamId);
  }
  if (message.type === "StopOffscreen") {
    StopOffscreen();
  }
});
