#include "TraceLog.h"

#include "AppPaths.h"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <nlohmann/json.hpp>
#include <random>
#include <sstream>

using nlohmann::json;

static std::string NowText() {
  auto now = std::chrono::system_clock::now();
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
  return std::to_string(ms);
}

TraceLog::TraceLog(std::string logDir) : logDir_(std::move(logDir)) {
  EnsureDirectory(logDir_);
  logPath_ = JoinPath(logDir_, "livesub.log");
}

std::string TraceLog::NewTraceId() const {
  std::random_device device;
  std::mt19937 generator(device());
  std::uniform_int_distribution<int> dist(0, 15);
  std::ostringstream out;
  out << NowText() << "-";
  for (int i = 0; i < 8; i++) {
    out << std::hex << dist(generator);
  }
  return out.str();
}

void TraceLog::RotateIfNeeded() {
  std::ifstream input(logPath_, std::ios::binary | std::ios::ate);
  if (!input) {
    return;
  }
  auto size = input.tellg();
  input.close();
  if (size < 1024 * 1024) {
    return;
  }
  std::string rotated = logPath_ + ".1";
  std::remove(rotated.c_str());
  std::rename(logPath_.c_str(), rotated.c_str());
}

void TraceLog::Write(
    const std::string& level,
    const std::string& traceId,
    const std::string& stage,
    const std::string& result,
    int durationMs,
    const std::string& message) {
  std::lock_guard<std::mutex> lock(mutex_);
  RotateIfNeeded();
  json body = {
      {"time", NowText()},
      {"traceId", traceId},
      {"level", level},
      {"stage", stage},
      {"result", result},
      {"durationMs", durationMs},
      {"message", message},
  };
  std::ofstream output(logPath_, std::ios::app);
  if (output) {
    output << body.dump() << "\n";
  }
}

std::vector<TraceEvent> TraceLog::Load(const std::string& traceId) const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<TraceEvent> events;
  std::ifstream input(logPath_);
  std::string line;
  while (std::getline(input, line)) {
    if (line.empty()) {
      continue;
    }
    try {
      json body = json::parse(line);
      if (body.value("traceId", "") != traceId) {
        continue;
      }
      TraceEvent event;
      event.time = body.value("time", "");
      event.traceId = body.value("traceId", "");
      event.level = body.value("level", "");
      event.stage = body.value("stage", "");
      event.result = body.value("result", "");
      event.durationMs = body.value("durationMs", 0);
      event.message = body.value("message", "");
      events.push_back(event);
    } catch (...) {
    }
  }
  return events;
}

std::vector<std::string> TraceLog::RecentTraceIds(int limit) const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<std::string> ids;
  std::ifstream input(logPath_);
  std::string line;
  while (std::getline(input, line)) {
    if (line.empty()) {
      continue;
    }
    try {
      json body = json::parse(line);
      std::string traceId = body.value("traceId", "");
      if (traceId.empty()) {
        continue;
      }
      if (ids.empty() || ids.back() != traceId) {
        ids.push_back(traceId);
      }
    } catch (...) {
    }
  }
  if (static_cast<int>(ids.size()) > limit) {
    ids.erase(ids.begin(), ids.end() - limit);
  }
  return ids;
}

std::string TraceLog::LogPath() const { return logPath_; }
