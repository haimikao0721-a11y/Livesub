#pragma once

#include "Providers.h"
#include "Types.h"

#include <string>
#include <vector>

class OpenModePipeline {
 public:
  OpenModePipeline();
  ~OpenModePipeline();
  OpenModePipeline(const OpenModePipeline&) = delete;
  OpenModePipeline& operator=(const OpenModePipeline&) = delete;
  ProviderResult ReadManga(const VisionRequest& request, bool useDict);
  ProviderResult Translate(const TranslateRequest& request, bool useDict);
  std::vector<std::string> TranslateBatch(
      const std::vector<std::string>& texts,
      const std::string& sourceLang,
      const std::string& targetLang,
      bool useDict);
  bool Available() const;

 private:
  std::string FindPython() const;
  std::string FindHelper() const;
  bool EnsureWorker();
  void StopWorker();
  std::string CallWorker(const std::string& requestJson);
  std::string ReadWorkerLine();
  std::string ReadWorkerJson();
  std::string RunOnce(const std::string& requestJson) const;

  void* processHandle_ = nullptr;
  void* threadHandle_ = nullptr;
  void* stdinWrite_ = nullptr;
  void* stdoutRead_ = nullptr;
  std::string outputBuffer_;
};
