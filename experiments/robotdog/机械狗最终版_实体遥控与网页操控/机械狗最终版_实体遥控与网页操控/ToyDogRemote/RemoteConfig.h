#pragma once
#include <stdint.h>
#include <stddef.h>
namespace RemoteConfig {
constexpr char DOG_NAME[] = "ToyDog-S3", DOG_MAC[] = "";
constexpr char SERVICE[] = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
constexpr char NUS_RX[] = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
constexpr char NUS_TX[] = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";
constexpr uint8_t POWER_HOLD = 16, POWER_KEY = 15, LED = 8;
constexpr uint8_t MIC_SCK = 13, MIC_WS = 14, MIC_SD = 17;
constexpr uint32_t DEBOUNCE_MS = 25, POWER_LONG_MS = 2500;
constexpr uint32_t COMMAND_TTL_MS = 350, HEARTBEAT_TIMEOUT_MS = 2500;
enum class KeyKind : uint8_t { Motion, Light, Ai };
struct KeyDef { uint8_t pin; char command; KeyKind kind; const char* label; };
// Front view, side keys from top to bottom; confirm the installed shell orientation.
constexpr KeyDef KEYS[] = {
 {4,'w',KeyKind::Motion,"前进 SW23"}, {7,'x',KeyKind::Motion,"后退 SW26"},
 {5,'l',KeyKind::Motion,"左转 SW24"}, {6,'d',KeyKind::Motion,"右转 SW25"},
 {11,'f',KeyKind::Motion,"前翻 SW19"}, {9,'k',KeyKind::Motion,"后翻 SW22"},
 {10,'L',KeyKind::Motion,"左翻 SW20"}, {12,'R',KeyKind::Motion,"右翻 SW21"},
 {40,'j',KeyKind::Motion,"蛙跳 SW28"}, {42,'h',KeyKind::Motion,"倒立 SW29"},
 {41,'c',KeyKind::Light,"机器狗灯光 SW27"}, {38,0,KeyKind::Ai,"AI对话 SW4"},
 {39,'g',KeyKind::Motion,"打招呼 SW3"}, {1,'u',KeyKind::Motion,"撒尿 SW2"},
 {2,'t',KeyKind::Motion,"锻炼 SW1"}
};
constexpr size_t KEY_COUNT = sizeof(KEYS)/sizeof(KEYS[0]);
}
