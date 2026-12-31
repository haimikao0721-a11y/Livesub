let mediaStream = null;
let audioContext = null;
let processor = null;
let sourceNode = null;
let sampleChunks = [];
let sampleCount = 0;
let startedAt = 0;
let sending = false;

function EncodeWav(samples, sampleRate) {
  const buffer = new ArrayBuffer(44 + samples.length * 2);
  const view = new DataView(buffer);
  const WriteText = (offset, text) => {
    for (let index = 0; index < text.length; index += 1) {
      view.setUint8(offset + index, text.charCodeAt(index));
    }
  };
  WriteText(0, "RIFF");
  view.setUint32(4, 36 + samples.length * 2, true);
  WriteText(8, "WAVE");
  WriteText(12, "fmt ");
  view.setUint32(16, 16, true);
  view.setUint16(20, 1, true);
  view.setUint16(22, 1, true);
  view.setUint32(24, sampleRate, true);
  view.setUint32(28, sampleRate * 2, true);
  view.setUint16(32, 2, true);
  view.setUint16(34, 16, true);
  WriteText(36, "data");
  view.setUint32(40, samples.length * 2, true);
  let offset = 44;
  for (let index = 0; index < samples.length; index += 1) {
    const sample = Math.max(-1, Math.min(1, samples[index]));
    view.setInt16(offset, sample < 0 ? sample * 0x8000 : sample * 0x7fff, true);
    offset += 2;
  }
  const bytes = new Uint8Array(buffer);
  let binary = "";
  for (let index = 0; index < bytes.length; index += 1) {
    binary += String.fromCharCode(bytes[index]);
  }
  return btoa(binary);
}

function Resample(samples, fromRate, toRate) {
  if (!fromRate || fromRate === toRate) {
    return samples;
  }
  const ratio = fromRate / toRate;
  const length = Math.max(1, Math.round(samples.length / ratio));
  const output = new Float32Array(length);
  for (let index = 0; index < length; index += 1) {
    const sourceIndex = index * ratio;
    const left = Math.floor(sourceIndex);
    const right = Math.min(samples.length - 1, left + 1);
    const weight = sourceIndex - left;
    output[index] = samples[left] * (1 - weight) + samples[right] * weight;
  }
  return output;
}

function HasSpeech(samples) {
  let peak = 0;
  for (let index = 0; index < samples.length; index += 1) {
    peak = Math.max(peak, Math.abs(samples[index]));
  }
  return peak > 0.01;
}

async function FlushSamples() {
  const inputRate = audioContext ? audioContext.sampleRate : 16000;
  const minSamples = Math.round(inputRate * 0.8);
  if (sending || sampleCount < minSamples) {
    return;
  }
  const samples = new Float32Array(sampleCount);
  let offset = 0;
  sampleChunks.forEach((chunk) => {
    samples.set(chunk, offset);
    offset += chunk.length;
  });
  sampleChunks = [];
  sampleCount = 0;
  if (!HasSpeech(samples)) {
    return;
  }
  const resampled = Resample(samples, inputRate, 16000);
  sending = true;
  try {
    const endMs = Date.now() - startedAt;
    const startMs = Math.max(0, endMs - Math.round((resampled.length / 16000) * 1000));
    await chrome.runtime.sendMessage({
      type: "AudioChunk",
      mediaUrl: "tab-audio",
      startMs,
      endMs,
      wavBase64: EncodeWav(resampled, 16000),
    });
  } catch (error) {
    console.warn("LiveSub audio chunk failed", error);
  } finally {
    sending = false;
  }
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
  audioContext = new AudioContext({ sampleRate: 16000 });
  sourceNode = audioContext.createMediaStreamSource(mediaStream);
  processor = audioContext.createScriptProcessor(4096, 1, 1);
  processor.onaudioprocess = (event) => {
    const input = event.inputBuffer.getChannelData(0);
    sampleChunks.push(new Float32Array(input));
    sampleCount += input.length;
    const targetSamples = Math.round((audioContext ? audioContext.sampleRate : 16000) * 3.2);
    if (sampleCount >= targetSamples) {
      FlushSamples();
    }
  };
  const muteNode = audioContext.createGain();
  muteNode.gain.value = 0;
  sourceNode.connect(processor);
  processor.connect(muteNode);
  muteNode.connect(audioContext.destination);
}

function StopOffscreen() {
  FlushSamples();
  if (processor) {
    processor.disconnect();
  }
  if (sourceNode) {
    sourceNode.disconnect();
  }
  if (audioContext) {
    audioContext.close();
  }
  if (mediaStream) {
    mediaStream.getTracks().forEach((track) => track.stop());
  }
  mediaStream = null;
  audioContext = null;
  processor = null;
  sourceNode = null;
  sampleChunks = [];
  sampleCount = 0;
}

async function PrefetchMedia(message) {
  if (!message || !message.mediaBase64) {
    return { ok: false };
  }
  const binary = atob(message.mediaBase64);
  const bytes = new Uint8Array(binary.length);
  for (let index = 0; index < binary.length; index += 1) {
    bytes[index] = binary.charCodeAt(index);
  }
  const audioContextForPrefetch = new AudioContext({ sampleRate: 16000 });
  try {
    const decoded = await audioContextForPrefetch.decodeAudioData(bytes.buffer.slice(0));
    const mono = decoded.numberOfChannels > 1 ? MixMono(decoded) : decoded.getChannelData(0);
    const samples = Resample(mono, decoded.sampleRate, 16000);
    const sliceSize = 16000 * 8;
    for (let offset = 0; offset < samples.length; offset += sliceSize) {
      const part = samples.subarray(offset, Math.min(samples.length, offset + sliceSize));
      if (!HasSpeech(part)) {
        continue;
      }
      await chrome.runtime.sendMessage({
        type: "AudioChunk",
        prefetch: true,
        mediaUrl: message.mediaUrl,
        mediaKey: message.mediaKey,
        startMs: Math.round((offset / 16000) * 1000),
        endMs: Math.round((Math.min(samples.length, offset + sliceSize) / 16000) * 1000),
        wavBase64: EncodeWav(part, 16000),
      });
    }
    return { ok: true };
  } catch (error) {
    return { ok: false, notice: "当前媒体无法直接拆出音轨，已改用页内采集。" };
  } finally {
    await audioContextForPrefetch.close();
  }
}

chrome.runtime.onMessage.addListener((message, sender, sendResponse) => {
  if (message.type === "StartOffscreen") {
    StartOffscreen(message.streamId);
  }
  if (message.type === "StopOffscreen") {
    StopOffscreen();
  }
  if (message.type === "PrefetchMedia") {
    PrefetchMedia(message).then((result) => sendResponse(result));
    return true;
  }
});
