#pragma once

#include <string>

std::string GetAppDataDir();
std::string GetExeDir();
std::string JoinPath(const std::string& left, const std::string& right);
bool EnsureDirectory(const std::string& path);
std::string ReadTextFile(const std::string& path);
bool WriteTextFile(const std::string& path, const std::string& text);
bool FileExists(const std::string& path);
std::string GetEnvOrEmpty(const char* name);
