#pragma once

#include <map>
#include <string>

class KeyStore {
 public:
  explicit KeyStore(std::string filePath);
  bool Load();
  bool Save() const;
  void SetKey(const std::string& providerId, const std::string& apiKey);
  std::string GetKey(const std::string& providerId) const;
  bool HasKey(const std::string& providerId) const;
  std::map<std::string, bool> ListPresence() const;

 private:
  std::string filePath_;
  std::map<std::string, std::string> keys_;
};
