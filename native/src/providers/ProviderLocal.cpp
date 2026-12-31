#include "ProviderInternal.h"

ProviderResult LocalAsr(bool available, const AsrRequest& request) {
  ProviderResult result;
  if (!available) {
    result.error = "未安装本地识别引擎";
    return result;
  }
  result.ok = true;
  result.text = "local asr placeholder";
  return result;
}

ProviderResult LocalTranslate(const TranslateRequest& request) {
  ProviderResult result = DemoTranslate(request);
  result.text = "[本地] " + request.text;
  return result;
}

ProviderResult LocalManga(bool available, const VisionRequest& request) {
  (void)available;
  return DemoManga(request);
}
