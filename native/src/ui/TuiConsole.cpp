#include "TuiConsole.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <iostream>

static int ColorCode(int color) {
  if (color == 1) return 36;
  if (color == 2) return 90;
  if (color == 3) return 33;
  if (color == 4) return 32;
  if (color == 5) return 97;
  return 37;
}

bool TuiConsole::Start() {
#ifdef _WIN32
  input_ = GetStdHandle(STD_INPUT_HANDLE);
  output_ = GetStdHandle(STD_OUTPUT_HANDLE);
  if (!input_ || !output_ || input_ == INVALID_HANDLE_VALUE || output_ == INVALID_HANDLE_VALUE) {
    return false;
  }
  GetConsoleMode(static_cast<HANDLE>(input_), &oldInputMode_);
  GetConsoleMode(static_cast<HANDLE>(output_), &oldOutputMode_);
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
  SetConsoleTitleW(L"LiveSub");
  DWORD outputMode = oldOutputMode_ | ENABLE_VIRTUAL_TERMINAL_PROCESSING | ENABLE_PROCESSED_OUTPUT;
  SetConsoleMode(static_cast<HANDLE>(output_), outputMode);
  SetConsoleMode(static_cast<HANDLE>(input_), ENABLE_WINDOW_INPUT | ENABLE_EXTENDED_FLAGS);
  HWND window = GetConsoleWindow();
  if (window) {
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int windowWidth = screenWidth > 1040 ? 980 : screenWidth - 40;
    int windowHeight = screenHeight > 700 ? 640 : screenHeight - 80;
    MoveWindow(window, 40, 30, windowWidth, windowHeight, TRUE);
  }
  CONSOLE_SCREEN_BUFFER_INFO info;
  if (GetConsoleScreenBufferInfo(static_cast<HANDLE>(output_), &info)) {
    COORD size;
    size.X = static_cast<SHORT>(info.srWindow.Right - info.srWindow.Left + 1);
    size.Y = static_cast<SHORT>(info.srWindow.Bottom - info.srWindow.Top + 1);
    SetConsoleScreenBufferSize(static_cast<HANDLE>(output_), size);
  }
  std::cout << "\x1b[?25l\x1b[2J\x1b[H" << std::flush;
  started_ = true;
  return true;
#else
  return false;
#endif
}

void TuiConsole::Stop() {
#ifdef _WIN32
  if (!started_) {
    return;
  }
  std::cout << "\x1b[0m\x1b[?25h\x1b[2J\x1b[H" << std::flush;
  if (input_) {
    SetConsoleMode(static_cast<HANDLE>(input_), oldInputMode_);
  }
  if (output_) {
    SetConsoleMode(static_cast<HANDLE>(output_), oldOutputMode_);
  }
  started_ = false;
#endif
}

int TuiConsole::Width() const {
#ifdef _WIN32
  CONSOLE_SCREEN_BUFFER_INFO info;
  if (output_ && GetConsoleScreenBufferInfo(static_cast<HANDLE>(output_), &info)) {
    return info.srWindow.Right - info.srWindow.Left + 1;
  }
#endif
  return 80;
}

int TuiConsole::Height() const {
#ifdef _WIN32
  CONSOLE_SCREEN_BUFFER_INFO info;
  if (output_ && GetConsoleScreenBufferInfo(static_cast<HANDLE>(output_), &info)) {
    return info.srWindow.Bottom - info.srWindow.Top + 1;
  }
#endif
  return 24;
}

void TuiConsole::Clear() {
  std::cout << "\x1b[2J\x1b[H" << std::flush;
}

void TuiConsole::Fill(int y, int color) {
  std::string line(static_cast<size_t>(Width()), ' ');
  WriteAt(0, y, line, color);
}

void TuiConsole::WriteAt(int x, int y, const std::string& text, int color) {
  if (y < 0 || y >= Height() || x >= Width()) {
    return;
  }
  int room = Width() - x;
  std::string clipped;
  int used = 0;
  for (size_t i = 0; i < text.size() && used < room;) {
    unsigned char ch = static_cast<unsigned char>(text[i]);
    size_t step = 1;
    int cells = 1;
    if ((ch & 0xE0) == 0xC0) step = 2;
    else if ((ch & 0xF0) == 0xE0) {
      step = 3;
      cells = 2;
    } else if ((ch & 0xF8) == 0xF0) {
      step = 4;
      cells = 2;
    }
    if (i + step > text.size() || used + cells > room) break;
    clipped.append(text, i, step);
    used += cells;
    i += step;
  }
  std::cout << "\x1b[" << (y + 1) << ";" << (x + 1) << "H"
            << "\x1b[" << ColorCode(color) << "m" << clipped << "\x1b[0m" << std::flush;
}

TuiKey TuiConsole::ReadKey(int timeoutMs) {
  TuiKey key;
#ifdef _WIN32
  if (!input_) {
    return key;
  }
  DWORD wait = WaitForSingleObject(static_cast<HANDLE>(input_), timeoutMs < 0 ? INFINITE : static_cast<DWORD>(timeoutMs));
  if (wait != WAIT_OBJECT_0) {
    return key;
  }
  INPUT_RECORD record;
  DWORD read = 0;
  if (!ReadConsoleInputW(static_cast<HANDLE>(input_), &record, 1, &read) || read == 0) {
    return key;
  }
  if (record.EventType != KEY_EVENT || !record.Event.KeyEvent.bKeyDown) {
    return key;
  }
  WORD vk = record.Event.KeyEvent.wVirtualKeyCode;
  wchar_t ch = record.Event.KeyEvent.uChar.UnicodeChar;
  bool ctrl = (record.Event.KeyEvent.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) != 0;
  if (vk == VK_UP) key.kind = TuiKeyKind::Up;
  else if (vk == VK_DOWN) key.kind = TuiKeyKind::Down;
  else if (vk == VK_LEFT) key.kind = TuiKeyKind::Left;
  else if (vk == VK_RIGHT) key.kind = TuiKeyKind::Right;
  else if (vk == VK_RETURN) key.kind = TuiKeyKind::Enter;
  else if (vk == VK_ESCAPE) key.kind = TuiKeyKind::Escape;
  else if (vk == VK_BACK) key.kind = TuiKeyKind::Backspace;
  else if (vk == VK_TAB) key.kind = TuiKeyKind::Tab;
  else if (vk == VK_F1 || ch == L'?') key.kind = TuiKeyKind::Help;
  else if (ctrl && (vk == 'C' || vk == 'Q')) key.kind = TuiKeyKind::Quit;
  else if (ch == L'q' || ch == L'Q') key.kind = TuiKeyKind::Quit;
  else if (ch == L'c' || ch == L'C') key.kind = TuiKeyKind::Copy;
  else if (ch >= 32) {
    key.kind = TuiKeyKind::Char;
    key.ch = ch;
  }
#endif
  return key;
}

bool TuiConsole::CopyText(const std::string& text) const {
#ifdef _WIN32
  if (!OpenClipboard(nullptr)) {
    return false;
  }
  EmptyClipboard();
  int wideSize = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
  HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, static_cast<SIZE_T>(wideSize) * sizeof(wchar_t));
  if (!memory) {
    CloseClipboard();
    return false;
  }
  wchar_t* locked = static_cast<wchar_t*>(GlobalLock(memory));
  MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, locked, wideSize);
  GlobalUnlock(memory);
  SetClipboardData(CF_UNICODETEXT, memory);
  CloseClipboard();
  return true;
#else
  return false;
#endif
}
