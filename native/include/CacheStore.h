#pragma once

#include "Types.h"

#include <string>
#include <vector>

class CacheStore {
 public:
  explicit CacheStore(std::string dbPath);
  ~CacheStore();
  bool Open();
  void Close();

  std::vector<SubtitleCue> LoadVideoCues(
      const std::string& mediaKey,
      const std::string& targetLang,
      int64_t startMs,
      int64_t endMs) const;
  std::vector<SubtitleCue> LoadVideoSourceCues(
      const std::string& mediaKey,
      int64_t startMs,
      int64_t endMs) const;
  bool SaveVideoCue(const std::string& mediaKey, const SubtitleCue& cue);
  bool HasVideoCache(const std::string& mediaKey) const;

  bool LoadMangaPage(
      const std::string& mediaKey,
      const std::string& pageKey,
      const std::string& targetLang,
      MangaPageResult& out) const;
  bool SaveMangaPage(const std::string& mediaKey, const MangaPageResult& page);

  bool ClearAll();
  bool ClearMedia(const std::string& mediaKey);
  int CountCues() const;

 private:
  std::string dbPath_;
  void* db_ = nullptr;
  bool Exec(const char* sql) const;
};
