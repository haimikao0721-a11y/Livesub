#pragma once

#include <string>

enum class TuiKeyKind {
  None,
  Up,
  Down,
  Left,
  Right,
  Enter,
  Escape,
  Backspace,
  Tab,
  Help,
  Copy,
  Quit,
  Char,
};

struct TuiKey {
  TuiKeyKind kind = TuiKeyKind::None;
  wchar_t ch = 0;
};

class TuiConsole {
 public:
  bool Start();
  void Stop();
  int Width() const;
  int Height() const;
  void Clear();
  void WriteAt(int x, int y, const std::string& text, int color);
  void Fill(int y, int color);
  TuiKey ReadKey(int timeoutMs);
  bool CopyText(const std::string& text) const;

 private:
  void* input_ = nullptr;
  void* output_ = nullptr;
  unsigned long oldInputMode_ = 0;
  unsigned long oldOutputMode_ = 0;
  bool started_ = false;
};
