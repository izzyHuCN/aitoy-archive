#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace VoiceWire {
constexpr char UUID[] = "6E400004-B5A3-F393-E0A9-E50E24DCCA9E";
constexpr uint8_t START=0xB0,END=0xB1,ABORT=0xB2,DATA=0xA0;
constexpr size_t MAX_OPUS=1275,HEADER=9;
inline uint16_t read16(const uint8_t* p) { return uint16_t(p[0])|(uint16_t(p[1])<<8); }
inline void write16(uint8_t* p,uint16_t v) { p[0]=uint8_t(v); p[1]=uint8_t(v>>8); }
// Callback-owned assembler. Reject stale streams, reordered, oversized or partial frames.
class Assembler {
 public:
  void start(uint16_t id) { session=id; enabled=true; assembling=false; completed=false; }
  void abort() { enabled=false; assembling=false; completed=false; }
  bool feed(const uint8_t* p,size_t n,uint32_t now) {
    if(!enabled || n<=HEADER || p[0]!=DATA || read16(p+1)!=session) return false;
    uint16_t seq=read16(p+3), offset=read16(p+5),total=read16(p+7);
    if(total==0 || total>MAX_OPUS || offset>=total || n-HEADER>size_t(total-offset)) { assembling=false; return false; }
    if(offset==0) {
      if(completed && uint16_t(seq-lastSequence)==0) return false;
      if(completed && uint16_t(seq-lastSequence)>=0x8000) return false;
      sequence=seq; expected=total; received=0; assembling=true;
    }
    if(!assembling || sequence!=seq || expected!=total || received!=offset ||
       (received>0 && uint32_t(now-lastAt)>500)) { assembling=false; return false; }
    memcpy(bytes+received,p+HEADER,n-HEADER); received+=uint16_t(n-HEADER); lastAt=now;
    if(received==expected) { assembling=false; completed=true; lastSequence=seq; return true; }
    return false;
  }
  const uint8_t* data() const { return bytes; }
  size_t size() const { return received; }
 private:
  uint8_t bytes[MAX_OPUS]={};
  uint16_t session=0,sequence=0,lastSequence=0,expected=0,received=0;
  uint32_t lastAt=0;
  bool enabled=false,assembling=false,completed=false;
};
}
