#pragma once

#include <mutex>
#include <string>
#include <vector>

struct TraceEvent {
  std::string time;
  std::string traceId;
  std::string level;
  std::string stage;
  std::string result;
  int durationMs = 0;
  std::string message;
};

class TraceLog {
 public:
  explicit TraceLog(std::string logDir);
  std::string NewTraceId() const;
  void Write(
      const std::string& level,
      const std::string& traceId,
      const std::string& stage,
      const std::string& result,
      int durationMs,
      const std::string& message);
  std::vector<TraceEvent> Load(const std::string& traceId) const;
  std::vector<std::string> RecentTraceIds(int limit) const;
  std::string LogPath() const;

 private:
  std::string logDir_;
  std::string logPath_;
  mutable std::mutex mutex_;
  void RotateIfNeeded();
};
