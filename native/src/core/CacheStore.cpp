#include "CacheStore.h"

#include "sqlite3.h"

#include <nlohmann/json.hpp>

CacheStore::CacheStore(std::string dbPath) : dbPath_(std::move(dbPath)) {}

CacheStore::~CacheStore() { Close(); }

bool CacheStore::Open() {
  sqlite3* db = nullptr;
  if (sqlite3_open(dbPath_.c_str(), &db) != SQLITE_OK) {
    return false;
  }
  db_ = db;
  const char* sql =
      "CREATE TABLE IF NOT EXISTS video_cues ("
      "media_key TEXT NOT NULL,"
      "start_ms INTEGER NOT NULL,"
      "end_ms INTEGER NOT NULL,"
      "source_lang TEXT,"
      "target_lang TEXT,"
      "source_text TEXT,"
      "translated_text TEXT,"
      "corrected INTEGER DEFAULT 0,"
      "PRIMARY KEY(media_key, start_ms, end_ms, target_lang)"
      ");"
      "CREATE TABLE IF NOT EXISTS manga_pages ("
      "media_key TEXT NOT NULL,"
      "page_key TEXT NOT NULL,"
      "target_lang TEXT NOT NULL,"
      "payload TEXT NOT NULL,"
      "PRIMARY KEY(media_key, page_key, target_lang)"
      ");";
  return Exec(sql);
}

void CacheStore::Close() {
  if (db_) {
    sqlite3_close(static_cast<sqlite3*>(db_));
    db_ = nullptr;
  }
}

bool CacheStore::Exec(const char* sql) const {
  if (!db_) {
    return false;
  }
  char* error = nullptr;
  int rc = sqlite3_exec(static_cast<sqlite3*>(db_), sql, nullptr, nullptr, &error);
  if (error) {
    sqlite3_free(error);
  }
  return rc == SQLITE_OK;
}

std::vector<SubtitleCue> CacheStore::LoadVideoCues(
    const std::string& mediaKey,
    const std::string& targetLang,
    int64_t startMs,
    int64_t endMs) const {
  std::vector<SubtitleCue> cues;
  if (!db_) {
    return cues;
  }
  const char* sql =
      "SELECT start_ms, end_ms, source_lang, target_lang, source_text, translated_text, corrected "
      "FROM video_cues WHERE media_key=? AND target_lang=? AND end_ms>=? AND start_ms<=? "
      "ORDER BY start_ms ASC;";
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(static_cast<sqlite3*>(db_), sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return cues;
  }
  sqlite3_bind_text(stmt, 1, mediaKey.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, targetLang.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_int64(stmt, 3, startMs);
  sqlite3_bind_int64(stmt, 4, endMs);
  while (sqlite3_step(stmt) == SQLITE_ROW) {
    SubtitleCue cue;
    cue.startMs = sqlite3_column_int64(stmt, 0);
    cue.endMs = sqlite3_column_int64(stmt, 1);
    cue.sourceLang = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    cue.targetLang = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    cue.sourceText = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    cue.translatedText = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
    cue.corrected = sqlite3_column_int(stmt, 6) != 0;
    cue.fromCache = true;
    cues.push_back(cue);
  }
  sqlite3_finalize(stmt);
  return cues;
}

std::vector<SubtitleCue> CacheStore::LoadVideoSourceCues(
    const std::string& mediaKey,
    int64_t startMs,
    int64_t endMs) const {
  std::vector<SubtitleCue> cues;
  if (!db_) {
    return cues;
  }
  const char* sql =
      "SELECT start_ms, end_ms, source_lang, target_lang, source_text, translated_text, corrected "
      "FROM video_cues WHERE media_key=? AND end_ms>=? AND start_ms<=? "
      "ORDER BY start_ms ASC;";
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(static_cast<sqlite3*>(db_), sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return cues;
  }
  sqlite3_bind_text(stmt, 1, mediaKey.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_int64(stmt, 2, startMs);
  sqlite3_bind_int64(stmt, 3, endMs);
  while (sqlite3_step(stmt) == SQLITE_ROW) {
    SubtitleCue cue;
    cue.startMs = sqlite3_column_int64(stmt, 0);
    cue.endMs = sqlite3_column_int64(stmt, 1);
    cue.sourceLang = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    cue.targetLang = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    cue.sourceText = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    cue.translatedText = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
    cue.corrected = sqlite3_column_int(stmt, 6) != 0;
    cue.fromCache = true;
    cues.push_back(cue);
  }
  sqlite3_finalize(stmt);
  return cues;
}

bool CacheStore::SaveVideoCue(const std::string& mediaKey, const SubtitleCue& cue) {
  if (!db_) {
    return false;
  }
  const char* sql =
      "INSERT OR REPLACE INTO video_cues "
      "(media_key, start_ms, end_ms, source_lang, target_lang, source_text, translated_text, corrected) "
      "VALUES (?, ?, ?, ?, ?, ?, ?, ?);";
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(static_cast<sqlite3*>(db_), sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return false;
  }
  sqlite3_bind_text(stmt, 1, mediaKey.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_int64(stmt, 2, cue.startMs);
  sqlite3_bind_int64(stmt, 3, cue.endMs);
  sqlite3_bind_text(stmt, 4, cue.sourceLang.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 5, cue.targetLang.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 6, cue.sourceText.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 7, cue.translatedText.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_int(stmt, 8, cue.corrected ? 1 : 0);
  bool ok = sqlite3_step(stmt) == SQLITE_DONE;
  sqlite3_finalize(stmt);
  return ok;
}

bool CacheStore::HasVideoCache(const std::string& mediaKey) const {
  if (!db_) {
    return false;
  }
  const char* sql = "SELECT 1 FROM video_cues WHERE media_key=? LIMIT 1;";
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(static_cast<sqlite3*>(db_), sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return false;
  }
  sqlite3_bind_text(stmt, 1, mediaKey.c_str(), -1, SQLITE_TRANSIENT);
  bool found = sqlite3_step(stmt) == SQLITE_ROW;
  sqlite3_finalize(stmt);
  return found;
}

bool CacheStore::LoadMangaPage(
    const std::string& mediaKey,
    const std::string& pageKey,
    const std::string& targetLang,
    MangaPageResult& out) const {
  if (!db_) {
    return false;
  }
  const char* sql =
      "SELECT payload FROM manga_pages WHERE media_key=? AND page_key=? AND target_lang=?;";
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(static_cast<sqlite3*>(db_), sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return false;
  }
  sqlite3_bind_text(stmt, 1, mediaKey.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, pageKey.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 3, targetLang.c_str(), -1, SQLITE_TRANSIENT);
  bool found = false;
  if (sqlite3_step(stmt) == SQLITE_ROW) {
    try {
      auto payload = nlohmann::json::parse(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
      out.pageKey = pageKey;
      out.targetLang = targetLang;
      out.sourceLang = payload.value("sourceLang", "");
      out.fromCache = true;
      out.blocks.clear();
      for (const auto& item : payload["blocks"]) {
        MangaBlock block;
        block.x = item.value("x", 0.0);
        block.y = item.value("y", 0.0);
        block.w = item.value("w", 0.0);
        block.h = item.value("h", 0.0);
        block.sourceText = item.value("sourceText", "");
        block.translatedText = item.value("translatedText", "");
        out.blocks.push_back(block);
      }
      found = true;
    } catch (...) {
      found = false;
    }
  }
  sqlite3_finalize(stmt);
  return found;
}

bool CacheStore::SaveMangaPage(const std::string& mediaKey, const MangaPageResult& page) {
  if (!db_) {
    return false;
  }
  nlohmann::json payload = {
      {"sourceLang", page.sourceLang},
      {"blocks", nlohmann::json::array()},
  };
  for (const auto& block : page.blocks) {
    payload["blocks"].push_back({
        {"x", block.x},
        {"y", block.y},
        {"w", block.w},
        {"h", block.h},
        {"sourceText", block.sourceText},
        {"translatedText", block.translatedText},
    });
  }
  const char* sql =
      "INSERT OR REPLACE INTO manga_pages (media_key, page_key, target_lang, payload) VALUES (?, ?, ?, ?);";
  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(static_cast<sqlite3*>(db_), sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return false;
  }
  std::string dumped = payload.dump();
  sqlite3_bind_text(stmt, 1, mediaKey.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, page.pageKey.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 3, page.targetLang.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 4, dumped.c_str(), -1, SQLITE_TRANSIENT);
  bool ok = sqlite3_step(stmt) == SQLITE_DONE;
  sqlite3_finalize(stmt);
  return ok;
}

bool CacheStore::ClearAll() {
  return Exec("DELETE FROM video_cues; DELETE FROM manga_pages;");
}

bool CacheStore::ClearMedia(const std::string& mediaKey) {
  if (!db_) {
    return false;
  }
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(static_cast<sqlite3*>(db_), "DELETE FROM video_cues WHERE media_key=?;", -1, &stmt, nullptr);
  sqlite3_bind_text(stmt, 1, mediaKey.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  sqlite3_prepare_v2(static_cast<sqlite3*>(db_), "DELETE FROM manga_pages WHERE media_key=?;", -1, &stmt, nullptr);
  sqlite3_bind_text(stmt, 1, mediaKey.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  return true;
}

int CacheStore::CountCues() const {
  if (!db_) {
    return 0;
  }
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(static_cast<sqlite3*>(db_), "SELECT COUNT(*) FROM video_cues;", -1, &stmt, nullptr);
  int count = 0;
  if (sqlite3_step(stmt) == SQLITE_ROW) {
    count = sqlite3_column_int(stmt, 0);
  }
  sqlite3_finalize(stmt);
  return count;
}
