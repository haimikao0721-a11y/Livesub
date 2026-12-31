#pragma once

#include "Types.h"

#include <nlohmann/json.hpp>
#include <string>

nlohmann::json CueToJson(const SubtitleCue& cue);
SubtitleCue CueFromJson(const nlohmann::json& body);
nlohmann::json MangaToJson(const MangaPageResult& page);
std::string MakeMediaKey(const std::string& urlOrPath);
std::string DetectLangHint(const std::string& text);
std::string Base64Encode(const std::vector<unsigned char>& data);
std::vector<unsigned char> Base64Decode(const std::string& text);
