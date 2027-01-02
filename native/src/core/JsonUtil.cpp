#include "JsonUtil.h"

#include <cctype>

nlohmann::json CueToJson(const SubtitleCue& cue) {
  return {
      {"startMs", cue.startMs},
      {"endMs", cue.endMs},
      {"sourceText", cue.sourceText},
      {"translatedText", cue.translatedText},
      {"sourceLang", cue.sourceLang},
      {"targetLang", cue.targetLang},
      {"corrected", cue.corrected},
      {"fromCache", cue.fromCache},
  };
}

SubtitleCue CueFromJson(const nlohmann::json& body) {
  SubtitleCue cue;
  cue.startMs = body.value("startMs", 0);
  cue.endMs = body.value("endMs", 0);
  cue.sourceText = body.value("sourceText", "");
  cue.translatedText = body.value("translatedText", "");
  cue.sourceLang = body.value("sourceLang", "");
  cue.targetLang = body.value("targetLang", "");
  cue.corrected = body.value("corrected", false);
  cue.fromCache = body.value("fromCache", false);
  return cue;
}

nlohmann::json MangaToJson(const MangaPageResult& page) {
  nlohmann::json blocks = nlohmann::json::array();
  for (const auto& block : page.blocks) {
    blocks.push_back({
        {"x", block.x},
        {"y", block.y},
        {"w", block.w},
        {"h", block.h},
        {"sourceText", block.sourceText},
        {"translatedText", block.translatedText},
    });
  }
  return {
      {"ok", page.errorCode.empty()},
      {"pageKey", page.pageKey},
      {"sourceLang", page.sourceLang},
      {"targetLang", page.targetLang},
      {"fromCache", page.fromCache},
      {"notice", page.notice},
      {"traceId", page.traceId},
      {"errorCode", page.errorCode},
      {"action", page.action},
      {"blocks", blocks},
  };
}

std::string MakeMediaKey(const std::string& urlOrPath) {
  std::string key = urlOrPath;
  auto hashPos = key.find('#');
  if (hashPos != std::string::npos) {
    key = key.substr(0, hashPos);
  }
  return key;
}

std::string DetectLangHint(const std::string& text) {
  int cjk = 0;
  int kana = 0;
  int hangul = 0;
  int cyrillic = 0;
  int latin = 0;
  for (unsigned char ch : text) {
    if (ch < 0x80) {
      if (std::isalpha(ch)) {
        latin += 1;
      }
    }
  }
  for (size_t i = 0; i < text.size();) {
    unsigned char ch = static_cast<unsigned char>(text[i]);
    if (ch < 0x80) {
      i += 1;
      continue;
    }
    if ((ch & 0xE0) == 0xC0 && i + 1 < text.size()) {
      unsigned int code = ((ch & 0x1F) << 6) | (static_cast<unsigned char>(text[i + 1]) & 0x3F);
      if (code >= 0x0400 && code <= 0x04FF) {
        cyrillic += 1;
      }
      i += 2;
      continue;
    }
    if ((ch & 0xF0) == 0xE0 && i + 2 < text.size()) {
      unsigned int code = ((ch & 0x0F) << 12) |
                          ((static_cast<unsigned char>(text[i + 1]) & 0x3F) << 6) |
                          (static_cast<unsigned char>(text[i + 2]) & 0x3F);
      if (code >= 0x3040 && code <= 0x30FF) {
        kana += 1;
      } else if ((code >= 0xAC00 && code <= 0xD7AF) || (code >= 0x1100 && code <= 0x11FF)) {
        hangul += 1;
      } else if (code >= 0x4E00 && code <= 0x9FFF) {
        cjk += 1;
      }
      i += 3;
      continue;
    }
    i += 1;
  }
  if (kana > 0) {
    return "ja";
  }
  if (hangul > 0) {
    return "ko";
  }
  if (cyrillic > latin) {
    return "ru";
  }
  if (cjk > latin) {
    return "zh";
  }
  if (latin > 0) {
    return "en";
  }
  return "auto";
}

static const char* BASE64_TABLE =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string Base64Encode(const std::vector<unsigned char>& data) {
  std::string out;
  int val = 0;
  int valb = -6;
  for (unsigned char ch : data) {
    val = (val << 8) + ch;
    valb += 8;
    while (valb >= 0) {
      out.push_back(BASE64_TABLE[(val >> valb) & 0x3F]);
      valb -= 6;
    }
  }
  if (valb > -6) {
    out.push_back(BASE64_TABLE[((val << 8) >> (valb + 8)) & 0x3F]);
  }
  while (out.size() % 4) {
    out.push_back('=');
  }
  return out;
}

std::vector<unsigned char> Base64Decode(const std::string& text) {
  std::vector<int> table(256, -1);
  for (int i = 0; i < 64; i++) {
    table[static_cast<unsigned char>(BASE64_TABLE[i])] = i;
  }
  std::vector<unsigned char> out;
  int val = 0;
  int valb = -8;
  for (unsigned char ch : text) {
    if (table[ch] == -1) {
      continue;
    }
    val = (val << 6) + table[ch];
    valb += 6;
    if (valb >= 0) {
      out.push_back(static_cast<unsigned char>((val >> valb) & 0xFF));
      valb -= 8;
    }
  }
  return out;
}
