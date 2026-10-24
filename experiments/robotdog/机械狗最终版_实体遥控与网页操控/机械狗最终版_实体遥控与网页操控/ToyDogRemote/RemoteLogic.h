#pragma once
#include "RemoteConfig.h"
enum class Edge : uint8_t { None, Down, Up };
// A button held at boot must first be stably released before it can emit presses.
class DebouncedKey {
 public:
  void begin(bool down,uint32_t now) { raw=stable=down; changedAt=now; armed=!down; }
  Edge update(bool down,uint32_t now) {
    if(down!=raw) { raw=down; changedAt=now; }
    if(raw==stable || uint32_t(now-changedAt)<RemoteConfig::DEBOUNCE_MS) return Edge::None;
    stable=raw;
    if(!stable && !armed) { armed=true; return Edge::None; }
    return armed?(stable?Edge::Down:Edge::Up):Edge::None;
  }
  bool isDown() const { return stable; }
 private:
  bool raw=false,stable=false,armed=false;
  uint32_t changedAt=0;
};
enum class PowerEvent : uint8_t { None, Stop, Shutdown };
class PowerKey {
 public:
  void begin(bool down,uint32_t now) { key.begin(down,now); }
  PowerEvent update(bool down,uint32_t now) {
    Edge edge=key.update(down,now);
    if(edge==Edge::Down) { pressedAt=now; tracking=true; }
    if(tracking && key.isDown() && uint32_t(now-pressedAt)>=RemoteConfig::POWER_LONG_MS) {
      tracking=false; return PowerEvent::Shutdown;
    }
    if(edge==Edge::Up && tracking) { tracking=false; return PowerEvent::Stop; }
    return PowerEvent::None;
  }
 private:
  DebouncedKey key;
  uint32_t pressedAt=0;
  bool tracking=false;
};
inline bool commandFresh(uint32_t sentAt,uint32_t now,uint32_t session,uint32_t activeSession) {
  return session==activeSession && uint32_t(now-sentAt)<=RemoteConfig::COMMAND_TTL_MS;
}
