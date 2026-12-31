#pragma once

#include "Providers.h"
#include "Types.h"

#include <string>

class OpenModePipeline {
 public:
  ProviderResult ReadManga(const VisionRequest& request) const;
  ProviderResult Translate(const TranslateRequest& request) const;
  bool Available() const;

 private:
  std::string FindPython() const;
  std::string FindHelper() const;
  std::string RunHelper(const std::string& requestJson) const;
};
