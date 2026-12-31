#include "OpenModePipeline.h"

#include "AppPaths.h"
#include "JsonUtil.h"

#include <cstdio>
#include <fstream>
#include <nlohmann/json.hpp>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using nlohmann::json;

static std::string Quote(const std::string& value) {
  return "\"" + value + "\"";
}

OpenModePipeline::OpenModePipeline() = default;

OpenModePipeline::~OpenModePipeline() {
  StopWorker();
}

std::string OpenModePipeline::FindPython() const {
  std::string configured = GetEnvOrEmpty("LIVESUB_PYTHON");
  if (!configured.empty()) {
    return configured;
  }
  if (FileExists("C:\\Program Files\\Python312\\python.exe")) {
    return "C:\\Program Files\\Python312\\python.exe";
  }
  return "python";
}

std::string OpenModePipeline::FindHelper() const {
  std::string configured = GetEnvOrEmpty("LIVESUB_OPEN_MODE_HELPER");
  if (!configured.empty() && FileExists(configured)) {
    return configured;
  }
  const char* names[] = {"OpenModeWorker.py", "OpenModePipeline.py"};
  for (const char* name : names) {
    std::string besideExe = JoinPath(JoinPath(GetExeDir(), "helpers"), name);
    if (FileExists(besideExe)) {
      return besideExe;
    }
    std::string parentHelpers = JoinPath(JoinPath(JoinPath(GetExeDir(), ".."), "helpers"), name);
    if (FileExists(parentHelpers)) {
      return parentHelpers;
    }
    std::string fromBuild = JoinPath(JoinPath(JoinPath(GetExeDir(), ".."), ".."), "helpers");
    std::string helper = JoinPath(fromBuild, name);
    if (FileExists(helper)) {
      return helper;
    }
#ifdef LIVESUB_SOURCE_DIR
    std::string fromSource = JoinPath(JoinPath(LIVESUB_SOURCE_DIR, "helpers"), name);
    if (FileExists(fromSource)) {
      return fromSource;
    }
#endif
  }
  return "";
}

bool OpenModePipeline::Available() const {
  return !FindHelper().empty();
}

void OpenModePipeline::StopWorker() {
#ifdef _WIN32
  if (stdinWrite_) {
    CloseHandle(static_cast<HANDLE>(stdinWrite_));
    stdinWrite_ = nullptr;
  }
  if (stdoutRead_) {
    CloseHandle(static_cast<HANDLE>(stdoutRead_));
    stdoutRead_ = nullptr;
  }
  if (processHandle_) {
    HANDLE process = static_cast<HANDLE>(processHandle_);
    if (WaitForSingleObject(process, 1500) == WAIT_TIMEOUT) {
      TerminateProcess(process, 1);
      WaitForSingleObject(process, 1000);
    }
    CloseHandle(process);
    processHandle_ = nullptr;
  }
  if (threadHandle_) {
    CloseHandle(static_cast<HANDLE>(threadHandle_));
    threadHandle_ = nullptr;
  }
#endif
  outputBuffer_.clear();
}

bool OpenModePipeline::EnsureWorker() {
#ifdef _WIN32
  if (processHandle_) {
    DWORD code = 0;
    if (GetExitCodeProcess(static_cast<HANDLE>(processHandle_), &code) && code == STILL_ACTIVE) {
      return true;
    }
    StopWorker();
  }
  std::string helper = FindHelper();
  if (helper.empty()) {
    return false;
  }
  SECURITY_ATTRIBUTES security;
  security.nLength = sizeof(security);
  security.lpSecurityDescriptor = nullptr;
  security.bInheritHandle = TRUE;
  HANDLE stdinRead = nullptr;
  HANDLE stdinWrite = nullptr;
  HANDLE stdoutRead = nullptr;
  HANDLE stdoutWrite = nullptr;
  if (!CreatePipe(&stdinRead, &stdinWrite, &security, 0) ||
      !CreatePipe(&stdoutRead, &stdoutWrite, &security, 0)) {
    return false;
  }
  SetHandleInformation(stdinWrite, HANDLE_FLAG_INHERIT, 0);
  SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0);
  STARTUPINFOA startup;
  ZeroMemory(&startup, sizeof(startup));
  startup.cb = sizeof(startup);
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = stdinRead;
  startup.hStdOutput = stdoutWrite;
  startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
  PROCESS_INFORMATION process;
  ZeroMemory(&process, sizeof(process));
  std::string command = Quote(FindPython()) + " " + Quote(helper);
  std::vector<char> commandBuffer(command.begin(), command.end());
  commandBuffer.push_back('\0');
  SetEnvironmentVariableA("PYTHONIOENCODING", "utf-8");
  SetEnvironmentVariableA("PYTHONUTF8", "1");
  BOOL started = CreateProcessA(
      nullptr,
      commandBuffer.data(),
      nullptr,
      nullptr,
      TRUE,
      CREATE_NO_WINDOW,
      nullptr,
      nullptr,
      &startup,
      &process);
  CloseHandle(stdinRead);
  CloseHandle(stdoutWrite);
  if (!started) {
    CloseHandle(stdinWrite);
    CloseHandle(stdoutRead);
    return false;
  }
  processHandle_ = process.hProcess;
  threadHandle_ = process.hThread;
  stdinWrite_ = stdinWrite;
  stdoutRead_ = stdoutRead;
  std::string ready = ReadWorkerJson();
  if (ready.find("\"ready\": true") == std::string::npos && ready.find("\"ready\":true") == std::string::npos) {
    StopWorker();
    return false;
  }
  return true;
#else
  return false;
#endif
}

std::string OpenModePipeline::ReadWorkerJson() {
  for (int attempt = 0; attempt < 20; ++attempt) {
    std::string line = ReadWorkerLine();
    if (line.empty()) {
      return "";
    }
    auto start = line.find('{');
    if (start != std::string::npos) {
      return line.substr(start);
    }
  }
  return "";
}

std::string OpenModePipeline::ReadWorkerLine() {
#ifdef _WIN32
  if (!stdoutRead_) {
    return "";
  }
  while (true) {
    auto newline = outputBuffer_.find('\n');
    if (newline != std::string::npos) {
      std::string line = outputBuffer_.substr(0, newline);
      outputBuffer_.erase(0, newline + 1);
      if (!line.empty() && line.back() == '\r') {
        line.pop_back();
      }
      return line;
    }
    char buffer[512];
    DWORD read = 0;
    if (!ReadFile(static_cast<HANDLE>(stdoutRead_), buffer, sizeof(buffer), &read, nullptr) || read == 0) {
      return "";
    }
    outputBuffer_.append(buffer, buffer + read);
  }
#else
  return "";
#endif
}

std::string OpenModePipeline::CallWorker(const std::string& requestJson) {
  if (!EnsureWorker()) {
    return RunOnce(requestJson);
  }
#ifdef _WIN32
  std::string payload = requestJson + "\n";
  DWORD written = 0;
  if (!WriteFile(static_cast<HANDLE>(stdinWrite_), payload.data(), static_cast<DWORD>(payload.size()), &written, nullptr)) {
    StopWorker();
    if (!EnsureWorker()) {
      return RunOnce(requestJson);
    }
    if (!WriteFile(static_cast<HANDLE>(stdinWrite_), payload.data(), static_cast<DWORD>(payload.size()), &written, nullptr)) {
      return "{\"ok\":false,\"error\":\"宽松模式常驻引擎写入失败。你可以稍后重试。\"}";
    }
  }
  std::string line = ReadWorkerJson();
  if (line.empty()) {
    StopWorker();
    return "{\"ok\":false,\"error\":\"宽松模式常驻引擎没有返回结果。请先运行 scripts/install-open-mode.ps1。\"}";
  }
  auto start = line.find('{');
  auto end = line.rfind('}');
  if (start == std::string::npos || end == std::string::npos || end < start) {
    return "{\"ok\":false,\"error\":\"宽松模式常驻引擎没有返回有效结果。\"}";
  }
  return line.substr(start, end - start + 1);
#else
  return RunOnce(requestJson);
#endif
}

std::string OpenModePipeline::RunOnce(const std::string& requestJson) const {
  std::string helper = FindHelper();
  if (helper.empty()) {
    return "{\"ok\":false,\"error\":\"未找到宽松模式辅助脚本。请确认 helpers/OpenModeWorker.py 存在。\"}";
  }
  std::string workDir = JoinPath(GetAppDataDir(), "open-mode");
  EnsureDirectory(workDir);
  std::string requestPath = JoinPath(workDir, "request.json");
  WriteTextFile(requestPath, requestJson);
  std::string output;
#ifdef _WIN32
  SECURITY_ATTRIBUTES security;
  security.nLength = sizeof(security);
  security.lpSecurityDescriptor = nullptr;
  security.bInheritHandle = TRUE;
  HANDLE readPipe = nullptr;
  HANDLE writePipe = nullptr;
  if (!CreatePipe(&readPipe, &writePipe, &security, 0)) {
    return "{\"ok\":false,\"error\":\"无法启动宽松模式辅助脚本。请确认已安装 Python。\"}";
  }
  SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);
  STARTUPINFOA startup;
  ZeroMemory(&startup, sizeof(startup));
  startup.cb = sizeof(startup);
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdOutput = writePipe;
  startup.hStdError = writePipe;
  startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  PROCESS_INFORMATION process;
  ZeroMemory(&process, sizeof(process));
  std::string command = Quote(FindPython()) + " " + Quote(helper) + " once " + Quote(requestPath);
  std::vector<char> commandBuffer(command.begin(), command.end());
  commandBuffer.push_back('\0');
  SetEnvironmentVariableA("PYTHONIOENCODING", "utf-8");
  SetEnvironmentVariableA("PYTHONUTF8", "1");
  BOOL started = CreateProcessA(
      nullptr,
      commandBuffer.data(),
      nullptr,
      nullptr,
      TRUE,
      CREATE_NO_WINDOW,
      nullptr,
      nullptr,
      &startup,
      &process);
  CloseHandle(writePipe);
  if (!started) {
    CloseHandle(readPipe);
    return "{\"ok\":false,\"error\":\"无法启动宽松模式辅助脚本。请确认已安装 Python。\"}";
  }
  char buffer[512];
  DWORD read = 0;
  while (ReadFile(readPipe, buffer, sizeof(buffer), &read, nullptr) && read > 0) {
    output.append(buffer, buffer + read);
  }
  WaitForSingleObject(process.hProcess, INFINITE);
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  CloseHandle(readPipe);
#else
  std::string command = Quote(FindPython()) + " " + Quote(helper) + " once " + Quote(requestPath);
  FILE* pipe = popen(command.c_str(), "r");
  if (!pipe) {
    return "{\"ok\":false,\"error\":\"无法启动宽松模式辅助脚本。请确认已安装 Python。\"}";
  }
  char buffer[512];
  while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
    output += buffer;
  }
  pclose(pipe);
#endif
  auto start = output.find('{');
  auto end = output.rfind('}');
  if (start == std::string::npos || end == std::string::npos || end < start) {
    return "{\"ok\":false,\"error\":\"宽松模式辅助脚本没有返回有效结果。请先运行 scripts/install-open-mode.ps1。\"}";
  }
  return output.substr(start, end - start + 1);
}

ProviderResult OpenModePipeline::ReadManga(const VisionRequest& request, bool useDict) {
  ProviderResult result;
  if (request.imageBytes.empty()) {
    result.error = "漫画图片为空。当前没有生成译文，你可以换一页再试。";
    return result;
  }
  std::string workDir = JoinPath(GetAppDataDir(), "open-mode");
  EnsureDirectory(workDir);
  std::string imagePath = JoinPath(workDir, "page.png");
  std::ofstream imageFile(imagePath, std::ios::binary | std::ios::trunc);
  imageFile.write(reinterpret_cast<const char*>(request.imageBytes.data()),
                  static_cast<std::streamsize>(request.imageBytes.size()));
  imageFile.close();

  json payload = {
      {"action", "manga"},
      {"imagePath", imagePath},
      {"sourceLang", request.sourceLang},
      {"targetLang", request.targetLang},
      {"useDict", useDict},
  };
  try {
    json body = json::parse(CallWorker(payload.dump()));
    if (!body.value("ok", false)) {
      result.error = body.value("error", "宽松模式没有完成本页识别。");
      return result;
    }
    for (const auto& item : body["blocks"]) {
      MangaBlock block;
      block.x = item.value("x", 0.1);
      block.y = item.value("y", 0.1);
      block.w = item.value("w", 0.3);
      block.h = item.value("h", 0.12);
      block.sourceText = item.value("sourceText", "");
      block.translatedText = item.value("translatedText", block.sourceText);
      result.blocks.push_back(block);
    }
    result.ok = !result.blocks.empty();
    if (!result.ok) {
      result.error = "当前页没有识别到可翻译文字。";
    }
  } catch (...) {
    result.error = "宽松模式结果解析失败。你可以稍后重试。";
  }
  return result;
}

std::vector<std::string> OpenModePipeline::TranslateBatch(
    const std::vector<std::string>& texts,
    const std::string& sourceLang,
    const std::string& targetLang,
    bool useDict) {
  std::vector<std::string> translated = texts;
  json payload = {
      {"action", "translateBatch"},
      {"texts", texts},
      {"sourceLang", sourceLang},
      {"targetLang", targetLang},
      {"useDict", useDict},
  };
  try {
    json body = json::parse(CallWorker(payload.dump()));
    if (!body.value("ok", false) || !body.contains("texts") || !body["texts"].is_array()) {
      return translated;
    }
    translated.clear();
    for (size_t index = 0; index < texts.size(); ++index) {
      if (index < body["texts"].size() && body["texts"][index].is_string()) {
        std::string text = body["texts"][index].get<std::string>();
        translated.push_back(text.empty() ? texts[index] : text);
      } else {
        translated.push_back(texts[index]);
      }
    }
  } catch (...) {
    return texts;
  }
  return translated;
}

ProviderResult OpenModePipeline::Translate(const TranslateRequest& request, bool useDict) {
  ProviderResult result;
  json payload = {
      {"action", "translate"},
      {"text", request.text},
      {"sourceLang", request.sourceLang},
      {"targetLang", request.targetLang},
      {"useDict", useDict},
  };
  try {
    json body = json::parse(CallWorker(payload.dump()));
    result.text = body.value("text", request.text);
    result.ok = body.value("ok", false) && !result.text.empty();
    if (!result.ok) {
      result.error = body.value("error", "机器翻译没有完成。已保留原文。");
      result.text = request.text;
    }
  } catch (...) {
    result.error = "机器翻译结果解析失败。已保留原文。";
    result.text = request.text;
  }
  return result;
}
