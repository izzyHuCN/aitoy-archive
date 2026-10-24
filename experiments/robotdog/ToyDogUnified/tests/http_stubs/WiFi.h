#pragma once
#include "../stubs/WiFi.h"
#include <memory>
struct TestConnection {
  std::string input, output;
  size_t readAt = 0, writeLimit = 7;
  bool connected = true;
  int writeRoom = 128;
};
inline std::shared_ptr<TestConnection> testPendingConnection;
class NetworkClient {
  std::shared_ptr<TestConnection> state;
 public:
  NetworkClient() = default;
  explicit NetworkClient(std::shared_ptr<TestConnection> s) : state(s) {}
  explicit operator bool() const { return bool(state); }
  bool connected() const { return state && state->connected; }
  int available() const { return int(state->input.size() - state->readAt); }
  int read() { return uint8_t(state->input[state->readAt++]); }
  int availableForWrite() const { return state->writeRoom; }
  size_t write(const uint8_t* data, size_t n) {
    n = std::min(n, state->writeLimit);
    state->output.append(reinterpret_cast<const char*>(data), n);
    return n;
  }
  void stop() { if (state) state->connected = false; }
};
class NetworkServer {
 public:
  explicit NetworkServer(uint16_t) {}
  void begin() {}
  void end() {}
  NetworkClient accept() {
    auto s = testPendingConnection;
    testPendingConnection.reset();
    return NetworkClient(s);
  }
};
