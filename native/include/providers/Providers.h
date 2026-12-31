#pragma once

#include "HttpClient.h"
#include "KeyStore.h"
#include "Types.h"

#include <string>
#include <vector>

struct AsrRequest {
  std::vector<unsigned char> wavBytes;
  std::string sourceLang;
  int64_t startMs = 0;
  int64_t endMs = 0;
};

struct TranslateRequest {
  std::string text;
  std::string sourceLang;
  std::string targetLang;
};

struct VisionRequest {
  std::vector<unsigned char> imageBytes;
  std::string mimeType;
  std::string sourceLang;
  std::string targetLang;
};

struct ProviderResult {
  bool ok = false;
  std::string text;
  std::string error;
  std::vector<MangaBlock> blocks;
};

struct ModelInfo {
  std::string id;
  std::string displayName;
  bool multimodal = false;
  std::string modalitySource;
};

std::vector<ModelInfo> ParseModelList(const std::string& body);

class SettingsStore;

class ProviderHub {
 public:
  ProviderHub(KeyStore& keyStore, HttpClient& httpClient, SettingsStore& settings);
  std::vector<ProviderInfo> ListProviders() const;
  ProviderResult Transcribe(const std::string& providerId, const AsrRequest& request) const;
  ProviderResult Translate(const std::string& providerId, const TranslateRequest& request) const;
  ProviderResult ReadManga(const std::string& providerId, const VisionRequest& request) const;
  std::vector<ModelInfo> ListModels(const std::string& providerId) const;
  ProviderResult TestLink(const std::string& providerId) const;
  std::string SelectedModel(const std::string& providerId) const;
  bool LocalAsrAvailable() const;
  bool LocalOcrAvailable() const;
  bool LocalLlmAvailable() const;
  std::string LocalLlmModel() const;

 private:
  KeyStore& keyStore_;
  HttpClient& httpClient_;
  SettingsStore& settings_;
};
