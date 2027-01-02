#include "HttpClient.h"

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#endif

#include <sstream>

#ifdef _WIN32
static std::wstring Utf8ToWide(const std::string& text) {
  if (text.empty()) {
    return L"";
  }
  int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
  std::wstring wide(size - 1, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wide.data(), size);
  return wide;
}

static bool CrackUrl(const std::string& url, URL_COMPONENTS& parts, std::wstring& wideUrl,
                     std::wstring& host, std::wstring& path) {
  wideUrl = Utf8ToWide(url);
  ZeroMemory(&parts, sizeof(parts));
  parts.dwStructSize = sizeof(parts);
  parts.dwSchemeLength = static_cast<DWORD>(-1);
  parts.dwHostNameLength = static_cast<DWORD>(-1);
  parts.dwUrlPathLength = static_cast<DWORD>(-1);
  parts.dwExtraInfoLength = static_cast<DWORD>(-1);
  if (!WinHttpCrackUrl(wideUrl.c_str(), 0, 0, &parts)) {
    return false;
  }
  host.assign(parts.lpszHostName, parts.dwHostNameLength);
  path.assign(parts.lpszUrlPath, parts.dwUrlPathLength);
  if (parts.dwExtraInfoLength > 0) {
    path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
  }
  return true;
}

static HttpResponse SendWinHttp(
    const std::string& method,
    const std::string& url,
    const std::map<std::string, std::string>& headers,
    const std::string& contentType,
    const std::string& body,
    int timeoutMs) {
  HttpResponse response;
  URL_COMPONENTS parts;
  std::wstring wideUrl;
  std::wstring host;
  std::wstring path;
  if (!CrackUrl(url, parts, wideUrl, host, path)) {
    response.error = "URL 无效";
    return response;
  }

  HINTERNET session = WinHttpOpen(L"LiveSub/0.1", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                  WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session) {
    response.error = "WinHTTP 初始化失败";
    return response;
  }
  if (timeoutMs > 0) {
    WinHttpSetTimeouts(session, timeoutMs, timeoutMs, timeoutMs, timeoutMs);
  } else {
    WinHttpSetTimeouts(session, 2000, 1500, 15000, 60000);
  }
  HINTERNET connect = WinHttpConnect(session, host.c_str(), parts.nPort, 0);
  if (!connect) {
    WinHttpCloseHandle(session);
    response.error = "连接失败";
    return response;
  }
  DWORD flags = (parts.nScheme == INTERNET_SCHEME_HTTPS) ? WINHTTP_FLAG_SECURE : 0;
  std::wstring wideMethod = Utf8ToWide(method);
  HINTERNET request = WinHttpOpenRequest(connect, wideMethod.c_str(), path.c_str(), nullptr,
                                         WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
  if (!request) {
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    response.error = "创建请求失败";
    return response;
  }

  std::wstring headerText;
  if (!contentType.empty()) {
    headerText += L"Content-Type: " + Utf8ToWide(contentType) + L"\r\n";
  }
  for (const auto& item : headers) {
    headerText += Utf8ToWide(item.first) + L": " + Utf8ToWide(item.second) + L"\r\n";
  }

  BOOL sent = WinHttpSendRequest(
      request,
      headerText.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : headerText.c_str(),
      headerText.empty() ? 0 : static_cast<DWORD>(-1),
      body.empty() ? WINHTTP_NO_REQUEST_DATA : (LPVOID)body.data(),
      static_cast<DWORD>(body.size()),
      static_cast<DWORD>(body.size()),
      0);
  if (!sent || !WinHttpReceiveResponse(request, nullptr)) {
    response.error = "请求发送失败";
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return response;
  }

  DWORD status = 0;
  DWORD statusSize = sizeof(status);
  WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                      WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX);
  response.status = static_cast<int>(status);

  std::string responseBody;
  while (true) {
    DWORD available = 0;
    if (!WinHttpQueryDataAvailable(request, &available) || available == 0) {
      break;
    }
    std::string chunk(available, '\0');
    DWORD read = 0;
    if (!WinHttpReadData(request, chunk.data(), available, &read)) {
      break;
    }
    chunk.resize(read);
    responseBody += chunk;
  }
  response.body = responseBody;
  WinHttpCloseHandle(request);
  WinHttpCloseHandle(connect);
  WinHttpCloseHandle(session);
  return response;
}
#endif

HttpResponse HttpClient::Get(
    const std::string& url,
    const std::map<std::string, std::string>& headers,
    int timeoutMs) const {
#ifdef _WIN32
  return SendWinHttp("GET", url, headers, "", "", timeoutMs);
#else
  HttpResponse response;
  response.error = "当前仅实现 Windows HTTP";
  return response;
#endif
}

HttpResponse HttpClient::PostJson(
    const std::string& url,
    const std::map<std::string, std::string>& headers,
    const std::string& jsonBody) const {
#ifdef _WIN32
  return SendWinHttp("POST", url, headers, "application/json", jsonBody, 0);
#else
  HttpResponse response;
  response.error = "当前仅实现 Windows HTTP";
  return response;
#endif
}

HttpResponse HttpClient::PostBytes(
    const std::string& url,
    const std::map<std::string, std::string>& headers,
    const std::string& contentType,
    const std::vector<unsigned char>& body) const {
#ifdef _WIN32
  std::string packed(body.begin(), body.end());
  return SendWinHttp("POST", url, headers, contentType, packed, 0);
#else
  HttpResponse response;
  response.error = "当前仅实现 Windows HTTP";
  return response;
#endif
}
