#include <cassert>
#include <iostream>
#include "../src/services/HttpControl.h"

std::shared_ptr<TestConnection> connect(const std::string& request) {
  auto c = std::make_shared<TestConnection>();
  c->input = request;
  testPendingConnection = c;
  return c;
}
std::string request(const char* line, const std::string& headers = "", const std::string& body = "") {
  return std::string(line) + "\r\nAuthorization: Basic test-auth\r\n" + headers + "\r\n" + body;
}
void drain(HttpControl& http, const std::shared_ptr<TestConnection>& c) {
  for (int i = 0; i < 20000 && c->connected; ++i) http.update(++testNow);
  assert(!c->connected);
}
std::string body(const std::shared_ptr<TestConnection>& c) {
  auto split = c->output.find("\r\n\r\n");
  assert(split != std::string::npos);
  return c->output.substr(split + 4);
}
int main() {
  BufferedInput input(InputOrigin::Http);
  HttpControl http(input);
  http.begin();
  // Flash page exceeds the old 4096-byte reply buffer; force 7-byte partial writes.
  auto page = connect(request("GET / HTTP/1.1", "User-Agent: " + std::string(1000, 'a') + "\r\n"));
  drain(http, page);
  assert(body(page) == kWebConsolePage);
  assert(page->output.find("Content-Length: " + std::to_string(strlen(kWebConsolePage))) != std::string::npos);
  assert(sizeof(HttpControl) < 4096); // No page-sized RAM allocation.

  http.setStatus("IDLE", "", 0, false);
  auto status = connect(request("GET /status HTTP/1.1"));
  http.update(++testNow); // Read a complete header and freeze the status response.
  http.setStatus("RUNNING", "forward", 3, false);
  drain(http, status);
  assert(body(status) == "{\"phase\":\"IDLE\",\"action\":\"\",\"queue\":0,\"uploading\":false}");

  auto command = connect(request("POST /cmd HTTP/1.1", "Content-Length: 1\r\n", "q"));
  InputEvent event;
  while (command->connected) {
    assert(!input.pop(event));
    http.update(++testNow);
  }
  assert(command->output.find("202 Accepted") != std::string::npos);
  assert(input.pop(event) && event.button == ButtonId::STOP && event.origin == InputOrigin::Http);
  assert(!input.pop(event));

  auto exerciseCommand = connect(request("POST /cmd HTTP/1.1", "Content-Length: 1\r\n", "t"));
  drain(http, exerciseCommand);
  assert(exerciseCommand->output.find("202 Accepted") != std::string::npos);
  assert(input.pop(event) && event.button == ButtonId::DANCE && event.origin == InputOrigin::Http);
  assert(!input.pop(event));

  auto unauthorized = connect("POST /cmd HTTP/1.1\r\nContent-Length: 1\r\n\r\nw");
  drain(http, unauthorized);
  assert(unauthorized->output.find("401 Unauthorized") != std::string::npos);
  assert(unauthorized->output.find("WWW-Authenticate: Basic") != std::string::npos);
  assert(!input.pop(event));
  for (const auto& malformed : {request("POST /cmd HTTP/1.1", "Content-Length: 2\r\n", "ww"),
                                request("POST /cmd HTTP/1.1", "Content-Length: 1\r\n", "z")}) {
    auto c = connect(malformed);
    drain(http, c);
    assert(c->output.find("400 Bad Request") != std::string::npos && !input.pop(event));
  }
  auto aborted = connect(request("POST /cmd HTTP/1.1", "Content-Length: 1\r\n", "w"));
  aborted->writeRoom = 0;
  http.update(++testNow);
  http.update(++testNow);
  http.update(testNow + 10001);
  assert(!aborted->connected && !input.pop(event));
  auto oversized = connect(std::string(1600, 'a'));
  drain(http, oversized);
  assert(oversized->output.find("413 Payload Too Large") != std::string::npos);
  http.end();
  std::cout << "PASS: full flash page, partial writes, frozen status, auth, command after response, timeout and bounded request\n";
}
