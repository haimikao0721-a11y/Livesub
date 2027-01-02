#include "AppPaths.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

std::string GetAppDataDir() {
#ifdef LIVESUB_TEST_MODE
  std::string testDir = JoinPath(std::filesystem::temp_directory_path().string(), "LiveSubTest");
  EnsureDirectory(testDir);
  return testDir;
#else
#ifdef _WIN32
  const char* appData = std::getenv("APPDATA");
  std::string base = appData ? appData : ".";
  std::string dir = JoinPath(base, "LiveSub");
#else
  const char* home = std::getenv("HOME");
  std::string dir = JoinPath(home ? home : ".", ".livesub");
#endif
  EnsureDirectory(dir);
  return dir;
#endif
}

std::string GetExeDir() {
#ifdef _WIN32
  char buffer[MAX_PATH] = {0};
  DWORD size = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
  if (size == 0) {
    return ".";
  }
  return std::filesystem::path(buffer).parent_path().string();
#else
  return std::filesystem::current_path().string();
#endif
}

std::string JoinPath(const std::string& left, const std::string& right) {
  return (std::filesystem::path(left) / right).string();
}

bool EnsureDirectory(const std::string& path) {
  std::error_code error;
  std::filesystem::create_directories(path, error);
  return !error;
}

std::string ReadTextFile(const std::string& path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    return "";
  }
  std::ostringstream buffer;
  buffer << input.rdbuf();
  return buffer.str();
}

bool WriteTextFile(const std::string& path, const std::string& text) {
  std::ofstream output(path, std::ios::binary | std::ios::trunc);
  if (!output) {
    return false;
  }
  output << text;
  return true;
}

bool FileExists(const std::string& path) {
  return std::filesystem::exists(path);
}

std::string GetEnvOrEmpty(const char* name) {
  const char* value = std::getenv(name);
  return value ? value : "";
}
