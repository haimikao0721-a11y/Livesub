#pragma once

#include "Engine.h"
#include "KeyStore.h"
#include "SettingsStore.h"

#include <atomic>
#include <string>
#include <thread>

class LocalServer {
 public:
  LocalServer(
      SettingsStore& settings,
      KeyStore& keys,
      CacheStore& cache,
      Engine& engine,
      ProviderHub& providers,
      std::string token);
  ~LocalServer();
  bool Start();
  void Stop();
  int Port() const;
  const std::string& Token() const;

 private:
  SettingsStore& settings_;
  KeyStore& keys_;
  CacheStore& cache_;
  Engine& engine_;
  ProviderHub& providers_;
  std::string token_;
  std::atomic<bool> running_{false};
  std::thread worker_;
  void* server_ = nullptr;
};
