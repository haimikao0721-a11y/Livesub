#pragma once

#include <cstdint>
#include <string>
#include <vector>

class AudioCapture {
 public:
  bool StartLoopback();
  void Stop();
  bool IsRunning() const;
  std::vector<unsigned char> CaptureWavMs(int durationMs);

 private:
  bool running_ = false;
};
