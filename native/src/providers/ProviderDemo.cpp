#include "ProviderInternal.h"

#include "LanguageStore.h"

#include <sstream>

std::string LangName(const std::string& code) {
  return SharedLanguages().LangName(code);
}

ProviderResult DemoAsr(const AsrRequest& request) {
  ProviderResult result;
  result.ok = true;
  std::ostringstream text;
  text << "demo speech " << request.startMs << "-" << request.endMs;
  result.text = text.str();
  return result;
}

ProviderResult DemoTranslate(const TranslateRequest& request) {
  ProviderResult result;
  result.ok = true;
  result.text = "[" + LangName(request.targetLang) + "] " + request.text;
  return result;
}

ProviderResult DemoManga(const VisionRequest& request) {
  ProviderResult result;
  result.ok = true;
  MangaBlock block;
  block.x = 0.12;
  block.y = 0.18;
  block.w = 0.36;
  block.h = 0.16;
  block.sourceText = "demo manga text";
  block.translatedText = "[" + LangName(request.targetLang) + "] demo manga text";
  result.blocks.push_back(block);
  result.text = block.translatedText;
  return result;
}
