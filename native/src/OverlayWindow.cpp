#include "OverlayWindow.h"

#ifdef _WIN32
#include <windows.h>
#endif

bool OverlayWindow::Create() {
#ifdef _WIN32
  hwnd_ = CreateWindowExW(
      WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
      L"STATIC",
      L"LiveSubOverlay",
      WS_POPUP,
      200,
      800,
      800,
      80,
      nullptr,
      nullptr,
      GetModuleHandleW(nullptr),
      nullptr);
  if (!hwnd_) {
    return false;
  }
  SetLayeredWindowAttributes(static_cast<HWND>(hwnd_), 0, 220, LWA_ALPHA);
  return true;
#else
  return false;
#endif
}

void OverlayWindow::Destroy() {
#ifdef _WIN32
  if (hwnd_) {
    DestroyWindow(static_cast<HWND>(hwnd_));
    hwnd_ = nullptr;
  }
#endif
}

void OverlayWindow::ShowCue(const std::string& line1, const std::string& line2, const OverlayStyle& style) {
#ifdef _WIN32
  if (!hwnd_) {
    return;
  }
  std::wstring text(line1.begin(), line1.end());
  if (!line2.empty()) {
    text += L"\n";
    text += std::wstring(line2.begin(), line2.end());
  }
  SetWindowTextW(static_cast<HWND>(hwnd_), text.c_str());
  ShowWindow(static_cast<HWND>(hwnd_), SW_SHOWNOACTIVATE);
  SetWindowPos(static_cast<HWND>(hwnd_), HWND_TOPMOST, 200, 800, 800, 40 + style.fontSize * 2, SWP_NOACTIVATE);
#else
  (void)line1;
  (void)line2;
  (void)style;
#endif
}

void OverlayWindow::Hide() {
#ifdef _WIN32
  if (hwnd_) {
    ShowWindow(static_cast<HWND>(hwnd_), SW_HIDE);
  }
#endif
}

bool OverlayWindow::IsCreated() const { return hwnd_ != nullptr; }
