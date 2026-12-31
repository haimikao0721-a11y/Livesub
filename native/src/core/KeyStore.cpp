#include "KeyStore.h"

#include "AppPaths.h"

#include <nlohmann/json.hpp>

#ifdef _WIN32
#include <windows.h>
#include <wincrypt.h>
#endif

using nlohmann::json;

static std::string ProtectText(const std::string& plain) {
#ifdef _WIN32
  DATA_BLOB input;
  input.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(plain.data()));
  input.cbData = static_cast<DWORD>(plain.size());
  DATA_BLOB output;
  if (!CryptProtectData(&input, L"LiveSub", nullptr, nullptr, nullptr, 0, &output)) {
    return plain;
  }
  std::string packed(reinterpret_cast<char*>(output.pbData), output.cbData);
  LocalFree(output.pbData);
  return packed;
#else
  return plain;
#endif
}

static std::string UnprotectText(const std::string& packed) {
#ifdef _WIN32
  DATA_BLOB input;
  input.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(packed.data()));
  input.cbData = static_cast<DWORD>(packed.size());
  DATA_BLOB output;
  if (!CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr, 0, &output)) {
    return packed;
  }
  std::string plain(reinterpret_cast<char*>(output.pbData), output.cbData);
  LocalFree(output.pbData);
  return plain;
#else
  return packed;
#endif
}

KeyStore::KeyStore(std::string filePath) : filePath_(std::move(filePath)) {}

bool KeyStore::Load() {
  keys_.clear();
  if (!FileExists(filePath_)) {
    return true;
  }
  std::string packed = ReadTextFile(filePath_);
  std::string plain = UnprotectText(packed);
  try {
    json body = json::parse(plain);
    for (auto it = body.begin(); it != body.end(); ++it) {
      if (it.value().is_string()) {
        keys_[it.key()] = it.value().get<std::string>();
      }
    }
    return true;
  } catch (...) {
    return false;
  }
}

bool KeyStore::Save() const {
  json body = json::object();
  for (const auto& item : keys_) {
    body[item.first] = item.second;
  }
  return WriteTextFile(filePath_, ProtectText(body.dump()));
}

void KeyStore::SetKey(const std::string& providerId, const std::string& apiKey) {
  if (apiKey.empty()) {
    keys_.erase(providerId);
  } else {
    keys_[providerId] = apiKey;
  }
}

std::string KeyStore::GetKey(const std::string& providerId) const {
  auto it = keys_.find(providerId);
  if (it == keys_.end()) {
    return "";
  }
  return it->second;
}

bool KeyStore::HasKey(const std::string& providerId) const {
  return !GetKey(providerId).empty();
}

std::map<std::string, bool> KeyStore::ListPresence() const {
  std::map<std::string, bool> presence;
  for (const auto& item : keys_) {
    presence[item.first] = !item.second.empty();
  }
  return presence;
}
