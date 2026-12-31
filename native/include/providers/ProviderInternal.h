#pragma once

#include "HttpClient.h"
#include "KeyStore.h"
#include "Providers.h"

#include <string>

std::string LangName(const std::string& code);
ProviderResult DemoAsr(const AsrRequest& request);
ProviderResult DemoTranslate(const TranslateRequest& request);
ProviderResult DemoManga(const VisionRequest& request);
ProviderResult LocalAsr(bool available, const AsrRequest& request);
ProviderResult LocalTranslate(
    HttpClient& httpClient,
    const std::string& url,
    const std::string& model,
    const TranslateRequest& request);
ProviderResult LocalManga(
    HttpClient& httpClient,
    bool available,
    const std::string& url,
    const std::string& model,
    const VisionRequest& request);
bool ProbeLocalLlm(HttpClient& httpClient, const std::string& chatUrl, std::string& detectedModel);
ProviderResult OpenAiCompatTranslate(
    HttpClient& httpClient,
    const std::string& url,
    const std::string& apiKey,
    const std::string& model,
    const TranslateRequest& request);
ProviderResult OpenAiCompatVision(
    HttpClient& httpClient,
    const std::string& url,
    const std::string& apiKey,
    const std::string& model,
    const VisionRequest& request);
ProviderResult ClaudeTranslate(HttpClient& httpClient, KeyStore& keyStore, const TranslateRequest& request);
ProviderResult ClaudeVision(HttpClient& httpClient, KeyStore& keyStore, const VisionRequest& request);
ProviderResult GeminiTranslate(HttpClient& httpClient, KeyStore& keyStore, const TranslateRequest& request);
ProviderResult GeminiVision(HttpClient& httpClient, KeyStore& keyStore, const VisionRequest& request);
ProviderResult DeepSeekAsr(HttpClient& httpClient, KeyStore& keyStore, const AsrRequest& request);
std::string ModelsUrlFromChat(const std::string& chatUrl);
std::string NormalizeChatUrl(const std::string& url);
bool IsOpenAiCompatProvider(const std::string& providerId);
