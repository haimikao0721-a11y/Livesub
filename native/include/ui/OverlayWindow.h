#pragma once

#include "SettingsStore.h"

#include <string>

class OverlayWindow {
 public:
  bool Create();
  void Destroy();
  void ShowCue(const std::string& line1, const std::string& line2, const OverlayStyle& style);
  void Hide();
  bool IsCreated() const;

 private:
  void* hwnd_ = nullptr;
};
