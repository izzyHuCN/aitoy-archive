#pragma once
#include "VoiceWire.h"
enum class VoiceState : uint8_t { Disabled, Idle, Connecting, Listening, Thinking, Speaking, Error };
struct VoicePacket {
  uint8_t type=0;
  uint16_t stream=0,sequence=0,length=0,durationMs=0;
  uint32_t generation=0;
  uint8_t data[VoiceWire::MAX_OPUS]={};
};
void voiceBegin();
void voiceToggle();
void voiceAbort();
void voiceSetTransport(bool available);
VoiceState voiceState();
bool voicePop(VoicePacket& packet);
bool voicePacketCurrent(const VoicePacket& packet);
bool voiceTakeAbort();
