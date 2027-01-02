#pragma once

#include <map>
#include <string>
#include <vector>

struct HttpResponse {
  int status = 0;
  std::string body;
  std::string error;
};

class HttpClient {
 public:
  HttpResponse Get(
      const std::string& url,
      const std::map<std::string, std::string>& headers,
      int timeoutMs = 0) const;
  HttpResponse PostJson(
      const std::string& url,
      const std::map<std::string, std::string>& headers,
      const std::string& jsonBody) const;
  HttpResponse PostBytes(
      const std::string& url,
      const std::map<std::string, std::string>& headers,
      const std::string& contentType,
      const std::vector<unsigned char>& body) const;
};
