/** HttpControl：WiFi窗口内的浏览器备选控制，增量解析、有界缓冲，请求2秒/响应10秒超时。
 * Basic用户名dog，密码复用TELNET_PASSWORD。POST /cmd单字符，先响应再入队。
 * GET /status仅提供主循环快照；网页从只读Flash分块发送，不复制到RAM响应数组。
 * 无readString/阻塞等待；WiFi关闭后网页不能打断动作。没有实现WebSocket，避免误导。
 */
#pragma once
#include <WiFi.h>
#include <mbedtls/base64.h>
#include "IInputSource.h"
#include "../hardware/NetworkConfig.h"
#include "WebConsolePage.h"
class HttpControl {
 public:
  explicit HttpControl(BufferedInput& input) : source(input), server(NetworkConfig::HTTP_PORT) {}
  void setStatus(const char* phase, const char* action, uint8_t queued, bool uploading) {
    // Strings are fixed firmware phase/action names, never client input.
    snprintf(status, sizeof(status),
             "{\"phase\":\"%s\",\"action\":\"%s\",\"queue\":%u,\"uploading\":%s}",
             phase, action ? action : "", unsigned(queued), uploading ? "true" : "false");
  }
  void begin() {
    char plain[160];
    snprintf(plain, sizeof(plain), "dog:%s", NetworkConfig::TELNET_PASSWORD);
    size_t n = 0;
    mbedtls_base64_encode(reinterpret_cast<unsigned char*>(auth), sizeof(auth) - 1, &n,
                          reinterpret_cast<unsigned char*>(plain), strlen(plain));
    auth[n] = '\0';
    memset(plain, 0, sizeof(plain));
    server.begin();
  }
  void end() {
    client.stop();
    server.end();
    reset();
  }
  void update(uint32_t now) {
    if (!client || !client.connected()) {
      client = server.accept();
      if (!client)
        return;
      reset();
      accepted = now;
    }
    if (now - accepted >= (responseSize ? kResponseTimeoutMs : kTimeoutMs)) {
      client.stop();
      reset();
      return;
    }
    if (responseSize) {
      int room = client.availableForWrite();
      if (room > 0) {
        const char* data = sent < headerSize ? response + sent : responseBody + sent - headerSize;
        size_t left = sent < headerSize ? headerSize - sent : responseSize - sent;
        size_t n = std::min(size_t(room), std::min(kWriteBudget, left));
        sent += client.write(reinterpret_cast<const uint8_t*>(data), n);
      }
      if (sent == responseSize) {
        if (command)
          source.feed(command, now);
        client.stop();
        reset();
      }
      return;
    }
    for (size_t n = 0; n < kReadBudget && client.available(); ++n) {
      if (size >= sizeof(request) - 1) {
        reply("413 Payload Too Large", "too large");
        return;
      }
      request[size++] = char(client.read());
      request[size] = '\0';
    }
    char* body = strstr(request, "\r\n\r\n");
    if (!body)
      return;
    body += 4;
    char supplied[256];
    bool found = header("Authorization", supplied, sizeof(supplied), body - 4);
    char expected[256];
    snprintf(expected, sizeof(expected), "Basic %s", auth);
    if (!found || strcmp(supplied, expected) != 0) {
      reply("401 Unauthorized", "", "text/plain", "WWW-Authenticate: Basic realm=\"ToyDog\"\r\n");
      return;
    }
    if (strncmp(request, "GET / HTTP/", 11) == 0) {
      reply("200 OK", kWebConsolePage, "text/html; charset=utf-8");
      return;
    }
    if (strncmp(request, "GET /status HTTP/", 17) == 0) {
      // Snapshot body must remain stable while a slow client receives it.
      snprintf(statusReply, sizeof(statusReply), "%s", status);
      reply("200 OK", statusReply, "application/json; charset=utf-8");
      return;
    }
    if (strncmp(request, "POST /cmd HTTP/", 15) != 0) {
      reply("404 Not Found", "use POST /cmd");
      return;
    }
    char length[24];
    if (!header("Content-Length", length, sizeof(length), body - 4) || strcmp(length, "1") != 0) {
      reply("400 Bad Request", "one command byte required");
      return;
    }
    if (size_t(body - request) >= size)
      return;
    ButtonId b;
    if (!decodeButton(uint8_t(*body), b)) {
      reply("400 Bad Request", "unknown command");
      return;
    }
    command = uint8_t(*body);
    reply("202 Accepted", "queued; motion closes WiFi, use BLE to interrupt");
  }

 private:
  static constexpr size_t kReadBudget = 64, kWriteBudget = 512;
  static constexpr uint32_t kTimeoutMs = 2000, kResponseTimeoutMs = 10000;
  BufferedInput& source;
  NetworkServer server;
  NetworkClient client;
  char auth[224]{}, request[1536]{}, response[512]{};
  char status[256] = "{\"phase\":\"BOOT_RESET\",\"action\":\"\",\"queue\":0,\"uploading\":false}";
  char statusReply[256]{};
  const char* responseBody = nullptr;
  size_t size = 0, responseSize = 0, headerSize = 0, sent = 0;
  uint32_t accepted = 0;
  uint8_t command = 0;
  bool header(const char* name, char* out, size_t capacity, const char* end) {
    const char* line = strstr(request, "\r\n");
    if (!line)
      return false;
    line += 2;
    size_t keyLength = strlen(name);
    while (line < end) {
      const char* next = strstr(line, "\r\n");
      if (!next || next > end)
        return false;
      if (size_t(next - line) > keyLength && strncasecmp(line, name, keyLength) == 0 &&
          line[keyLength] == ':') {
        const char* value = line + keyLength + 1;
        while (value < next && *value == ' ')
          ++value;
        size_t n = next - value;
        while (n && value[n - 1] == ' ')
          --n;
        if (n >= capacity)
          return false;
        memcpy(out, value, n);
        out[n] = '\0';
        return true;
      }
      line = next + 2;
    }
    return false;
  }
  void reset() {
    size = responseSize = headerSize = sent = 0;
    responseBody = nullptr;
    command = 0;
    request[0] = '\0';
  }
  void reply(const char* code, const char* body, const char* type = "text/plain; charset=utf-8",
             const char* extra = "") {
    snprintf(response, sizeof(response),
             "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %u\r\nCache-Control: no-store\r\n"
             "X-Content-Type-Options: nosniff\r\n%sConnection: close\r\n\r\n",
             code, type, unsigned(strlen(body)), extra);
    headerSize = strlen(response);
    responseBody = body;
    responseSize = headerSize + strlen(body);
  }
};
