#include "AudioCapture.h"

bool AudioCapture::StartLoopback() {
  running_ = true;
  return true;
}

void AudioCapture::Stop() { running_ = false; }

bool AudioCapture::IsRunning() const { return running_; }

std::vector<unsigned char> AudioCapture::CaptureWavMs(int durationMs) {
  const int sampleRate = 16000;
  const int samples = sampleRate * durationMs / 1000;
  std::vector<unsigned char> wav(44 + samples * 2, 0);
  auto write32 = [&](int offset, int value) {
    wav[offset] = static_cast<unsigned char>(value & 0xFF);
    wav[offset + 1] = static_cast<unsigned char>((value >> 8) & 0xFF);
    wav[offset + 2] = static_cast<unsigned char>((value >> 16) & 0xFF);
    wav[offset + 3] = static_cast<unsigned char>((value >> 24) & 0xFF);
  };
  auto write16 = [&](int offset, int value) {
    wav[offset] = static_cast<unsigned char>(value & 0xFF);
    wav[offset + 1] = static_cast<unsigned char>((value >> 8) & 0xFF);
  };
  wav[0] = 'R'; wav[1] = 'I'; wav[2] = 'F'; wav[3] = 'F';
  write32(4, 36 + samples * 2);
  wav[8] = 'W'; wav[9] = 'A'; wav[10] = 'V'; wav[11] = 'E';
  wav[12] = 'f'; wav[13] = 'm'; wav[14] = 't'; wav[15] = ' ';
  write32(16, 16);
  write16(20, 1);
  write16(22, 1);
  write32(24, sampleRate);
  write32(28, sampleRate * 2);
  write16(32, 2);
  write16(34, 16);
  wav[36] = 'd'; wav[37] = 'a'; wav[38] = 't'; wav[39] = 'a';
  write32(40, samples * 2);
  return wav;
}
