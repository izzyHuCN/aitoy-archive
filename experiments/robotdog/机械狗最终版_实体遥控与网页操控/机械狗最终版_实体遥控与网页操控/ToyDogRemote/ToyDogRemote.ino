
/** 星优2代实体遥控器 / Arduino-ESP32 3.3.11 / ESP32-S3 / BLE NUS.
 * 原理图证据在 ../硬件核对/。按一次执行一次；BLE调用不阻塞按键/开关机。
 */
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <atomic>
#include "RemoteLogic.h"
#include "VoiceBridge.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

using namespace RemoteConfig;
enum class LinkState : uint8_t { Starting, Scanning, Connecting, Ready, Backoff, Failed };
struct LinkInfo {
  LinkState state=LinkState::Starting;
  uint32_t session=0, heartbeatAt=0, sentAt=0;
  bool disconnected=false;
  char phase[21]={};
};
static LinkInfo linkInfo;
static portMUX_TYPE linkMux=portMUX_INITIALIZER_UNLOCKED;
static QueueHandle_t commands=nullptr;
struct Command { char value; uint32_t at,session; };
static DebouncedKey keys[KEY_COUNT];
static PowerKey powerKey;
static bool clearBinding=false;
static std::atomic<bool> shuttingDown{false};
static uint32_t shutdownAt=0,errorAt=0;
static bool errorVisible=false;
static uint8_t lightMode=0; // status / white / color cycle / off

static LinkInfo snapshot() {
  portENTER_CRITICAL(&linkMux);
  LinkInfo result=linkInfo;
  portEXIT_CRITICAL(&linkMux);
  return result;
}
static void setState(LinkState next) {
  portENTER_CRITICAL(&linkMux);
  linkInfo.state=next;
  if(next!=LinkState::Ready) ++linkInfo.session;
  portEXIT_CRITICAL(&linkMux);
}
static bool ready(const LinkInfo& info,uint32_t now) {
  return info.state==LinkState::Ready && !info.disconnected &&
         uint32_t(now-info.heartbeatAt)<=HEARTBEAT_TIMEOUT_MS;
}
static void errorFlash(uint32_t now) { errorAt=now; errorVisible=true; }
static bool enqueue(char command,bool urgent=false) {
  LinkInfo info=snapshot();
  uint32_t now=millis();
  if(!commands || !ready(info,now)) {
    Serial.printf("[KEY] '%c' rejected: dog not connected\n",command);
    errorFlash(now); return false;
  }
  if(urgent) xQueueReset(commands);
  Command item{command,now,info.session};
  if(xQueueSend(commands,&item,0)!=pdPASS) {
    Serial.println("[KEY] rejected: transport queue full");
    errorFlash(now); return false;
  }
  return true;
}

static char candidateMac[18]={},selectedMac[18]={};
static uint8_t candidateType=0;
static bool candidateFound=false;
static BLEUUID serviceUuid(SERVICE),rxUuid(NUS_RX),txUuid(NUS_TX);
static bool sendVoice(BLERemoteCharacteristic* audio,const VoicePacket& p,size_t packetLimit) {
  if(!audio || !voicePacketCurrent(p)) return true;
  uint8_t chunk[512];
  chunk[0]=p.type; VoiceWire::write16(chunk+1,p.stream);
  if(p.type!=VoiceWire::DATA) return audio->writeValue(chunk,3,true);
  size_t offset=0;
  while(offset<p.length) {
    if(!voicePacketCurrent(p)) return true;
    size_t n=std::min(p.length-offset,packetLimit-VoiceWire::HEADER);
    chunk[0]=VoiceWire::DATA; VoiceWire::write16(chunk+1,p.stream);
    VoiceWire::write16(chunk+3,p.sequence); VoiceWire::write16(chunk+5,uint16_t(offset));
    VoiceWire::write16(chunk+7,p.length); memcpy(chunk+VoiceWire::HEADER,p.data+offset,n);
    if(!audio->writeValue(chunk,n+VoiceWire::HEADER,true)) return false;
    offset+=n;
  }
  return true;
}
class ScanCallbacks final : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice device) override {
    if(!device.haveName() || device.getName()!=DOG_NAME ||
       !device.isAdvertisingService(serviceUuid)) return;
    String address=device.getAddress().toString();
    portENTER_CRITICAL(&linkMux);
    if(!candidateFound && (!selectedMac[0] || address.equalsIgnoreCase(selectedMac))) {
      snprintf(candidateMac,sizeof(candidateMac),"%s",address.c_str());
      candidateType=device.getAddressType(); candidateFound=true;
    }
    portEXIT_CRITICAL(&linkMux);
  }
};
static ScanCallbacks scanCallbacks;
class ClientCallbacks final : public BLEClientCallbacks {
  void onConnect(BLEClient*) override {}
  void onDisconnect(BLEClient*) override {
    portENTER_CRITICAL(&linkMux);
    linkInfo.disconnected=true; ++linkInfo.session;
    portEXIT_CRITICAL(&linkMux);
  }
};
static ClientCallbacks clientCallbacks;
static void onNotify(BLERemoteCharacteristic*,uint8_t* data,size_t length,bool) {
  if(!length) return;
  size_t n=length<20?length:20;
  portENTER_CRITICAL(&linkMux);
  memcpy(linkInfo.phase,data,n); linkInfo.phase[n]=0;
  linkInfo.heartbeatAt=millis();
  portEXIT_CRITICAL(&linkMux);
}

static void bluetoothWorker(void*) {
  Preferences preferences;
  bool nvsOk=preferences.begin("dog-remote",false);
  if(nvsOk && clearBinding) preferences.remove("dog-mac");
  String saved=DOG_MAC[0]?String(DOG_MAC):(nvsOk?preferences.getString("dog-mac",""):String());
  snprintf(selectedMac,sizeof(selectedMac),"%s",saved.c_str());
  if(!nvsOk) Serial.println("[BIND] NVS unavailable; address cannot be saved");
  BLEDevice::init("ToyDog-Remote");
  BLEDevice::setMTU(517);
  BLEDevice::setPower(ESP_PWR_LVL_P9);
  BLEScan* scan=BLEDevice::getScan();
  scan->setAdvertisedDeviceCallbacks(&scanCallbacks,true);
  scan->setActiveScan(true); scan->setInterval(100); scan->setWindow(80);
  BLEClient* client=nullptr;
  BLERemoteCharacteristic* rx=nullptr;
  uint32_t backoffMs=500;
  for(;;) {
    if(shuttingDown) { vTaskDelay(pdMS_TO_TICKS(20)); continue; }
    setState(LinkState::Scanning);
    portENTER_CRITICAL(&linkMux);
    candidateFound=false; candidateMac[0]=0;
    portEXIT_CRITICAL(&linkMux);
    if(!scan->start(3,nullptr,false)) {
      setState(LinkState::Backoff); vTaskDelay(pdMS_TO_TICKS(500)); continue;
    }
    char address[18]={};
    uint8_t addressType=0;
    while(scan->isScanning()) {
      portENTER_CRITICAL(&linkMux);
      bool found=candidateFound;
      if(found) { memcpy(address,candidateMac,sizeof(address)); addressType=candidateType; }
      portEXIT_CRITICAL(&linkMux);
      if(found || shuttingDown) break;
      vTaskDelay(pdMS_TO_TICKS(20));
    }
    scan->stop();
    if(!address[0]) {
      portENTER_CRITICAL(&linkMux);
      if(candidateFound) { memcpy(address,candidateMac,sizeof(address)); addressType=candidateType; }
      portEXIT_CRITICAL(&linkMux);
    }
    scan->clearResults();
    if(!address[0] || shuttingDown) { vTaskDelay(pdMS_TO_TICKS(100)); continue; }
    setState(LinkState::Connecting);
    Serial.printf("[LINK] connecting %s\n",address);
    client=BLEDevice::createClient();
    client->setClientCallbacks(&clientCallbacks);
    bool connected=client->connect(BLEAddress(String(address)),addressType,4000);
    BLERemoteCharacteristic* tx=nullptr;
    BLERemoteCharacteristic* audio=nullptr;
    size_t packetLimit=0;
    if(connected) {
      client->setMTU(517);
      BLERemoteService* service=client->getService(serviceUuid);
      if(service) {
        rx=service->getCharacteristic(rxUuid); tx=service->getCharacteristic(txUuid);
        audio=service->getCharacteristic(BLEUUID(VoiceWire::UUID));
      }
      connected=rx && tx && rx->canWrite() && tx->canNotify() && tx->subscribe(true,onNotify);
      packetLimit=std::min(size_t(client->getMTU()-3),size_t(512));
      if(!audio || !audio->canWrite() || packetLimit<180 || !audio->canRead() || audio->readValue()!="READY") audio=nullptr;
    }
    if(connected && client->isConnected() && !shuttingDown) {
      xQueueReset(commands);
      portENTER_CRITICAL(&linkMux);
      linkInfo.disconnected=false; linkInfo.heartbeatAt=millis();
      ++linkInfo.session; linkInfo.state=LinkState::Ready;
      portEXIT_CRITICAL(&linkMux);
      if(!selectedMac[0]) {
        portENTER_CRITICAL(&linkMux);
        memcpy(selectedMac,address,sizeof(selectedMac));
        portEXIT_CRITICAL(&linkMux);
        if(nvsOk && !preferences.putString("dog-mac",address)) Serial.println("[BIND] save failed");
      }
      Serial.printf("[LINK] ready; dog=%s\n",address);
      voiceSetTransport(audio!=nullptr);
      backoffMs=500;
      uint32_t nextAudioAt=millis();
      while(client->isConnected()) {
        LinkInfo info=snapshot();
        if(!ready(info,millis())) break;
        Command item;
        if(xQueueReceive(commands,&item,pdMS_TO_TICKS(5))==pdPASS) {
          info=snapshot();
          if(!ready(info,millis()) || !commandFresh(item.at,millis(),item.session,info.session)) continue;
          uint8_t byte=uint8_t(item.value);
          if(!rx->writeValue(&byte,1,true)) { Serial.println("[LINK] write failed"); break; }
          portENTER_CRITICAL(&linkMux);
          linkInfo.sentAt=millis();
          portEXIT_CRITICAL(&linkMux);
          Serial.printf("[TX] '%c' acknowledged by GATT\n",item.value);
        }
        if(audio && voiceTakeAbort()) {
          uint8_t abortPacket[3]={VoiceWire::ABORT,0,0};
          if(!audio->writeValue(abortPacket,3,true)) break;
          nextAudioAt=millis();
        }
        if(audio && int32_t(millis()-nextAudioAt)>=0) {
          VoicePacket packet;
          if(voicePop(packet) && voicePacketCurrent(packet)) {
            uint32_t sentAt=millis();
            if(!sendVoice(audio,packet,packetLimit)) { Serial.println("[AI] BLE audio write failed"); break; }
            if(packet.type==VoiceWire::DATA) {
              if(int32_t(sentAt-nextAudioAt)>200) nextAudioAt=sentAt;
              nextAudioAt+=packet.durationMs;
            } else nextAudioAt=sentAt;
          }
        }
      }
    }
    voiceSetTransport(false);
    setState(LinkState::Backoff);
    xQueueReset(commands); rx=nullptr;
    if(client->isConnected()) {
      client->disconnect();
      uint32_t start=millis();
      while(client->isConnected() && uint32_t(millis()-start)<1000) vTaskDelay(pdMS_TO_TICKS(10));
    }
    vTaskDelay(pdMS_TO_TICKS(100));
    delete client; client=nullptr;
    Serial.println("[LINK] disconnected; queued keys discarded");
    vTaskDelay(pdMS_TO_TICKS(backoffMs));
    backoffMs=backoffMs<4000?backoffMs*2:4000;
  }
}

static void pollKeys(uint32_t now) {
  Edge edges[KEY_COUNT];
  for(size_t i=0;i<KEY_COUNT;++i) edges[i]=keys[i].update(digitalRead(KEYS[i].pin)==LOW,now);
  size_t motionPresses=0;
  for(size_t i=0;i<KEY_COUNT;++i)
    if(edges[i]==Edge::Down && KEYS[i].kind==KeyKind::Motion) ++motionPresses;
  if(motionPresses>1) { enqueue('q',true); errorFlash(now); }
  for(size_t i=0;i<KEY_COUNT;++i) {
    if(edges[i]!=Edge::Down) continue;
    Serial.printf("[KEY] %s GPIO%u\n",KEYS[i].label,KEYS[i].pin);
    switch(KEYS[i].kind) {
      case KeyKind::Light: enqueue(KEYS[i].command); break;
      case KeyKind::Ai:
        if(motionPresses) { errorFlash(now); break; }
        voiceToggle();
        if(voiceState()==VoiceState::Disabled || voiceState()==VoiceState::Error) errorFlash(now);
        break;
      case KeyKind::Motion:
        if(voiceState()!=VoiceState::Disabled) voiceAbort();
        if(motionPresses>1) break;
        if(i<4 && ((i<2 && keys[0].isDown() && keys[1].isDown()) ||
                   (i>=2 && keys[2].isDown() && keys[3].isDown()))) {
          enqueue('q',true); errorFlash(now);
        } else enqueue(KEYS[i].command);
        break;
    }
  }
}
static void drawLed(uint32_t now) {
  uint8_t r=0,g=0,b=0;
  LinkInfo info=snapshot();
  if(shuttingDown) r=now/120%2?24:0;
  else if(errorVisible && uint32_t(now-errorAt)<400) r=24;
  else {
    errorVisible=false;
    VoiceState voice=voiceState();
    if(voice==VoiceState::Listening) { r=16; b=24; }
    else if(voice==VoiceState::Thinking) { r=20; g=12; }
    else if(voice==VoiceState::Speaking) { g=16; b=24; }
    else if(voice==VoiceState::Error) r=16;
    else
    if(lightMode==1) r=g=b=24;
    else if(lightMode==2) { uint8_t c=now/600%3; r=c==0?24:0; g=c==1?24:0; b=c==2?24:0; }
    else if(lightMode==0) {
      if(info.state==LinkState::Failed) r=24;
      else if(ready(info,now)) { if(uint32_t(now-info.sentAt)<100) b=24; else g=strcmp(info.phase,"RUNNING")==0?24:10; }
      else b=now/500%2?16:0;
    }
  }
  static uint32_t previous=UINT32_MAX;
  uint32_t color=(uint32_t(r)<<16)|(uint32_t(g)<<8)|b;
  if(color!=previous) { rgbLedWrite(LED,r,g,b); previous=color; }
}
void setup() {
  // Arduino-ESP32 3.x ignores digitalWrite until the pin is registered as GPIO.
  pinMode(POWER_HOLD,OUTPUT);
  digitalWrite(POWER_HOLD,HIGH);
  pinMode(POWER_KEY,INPUT_PULLUP); Serial.begin(115200);
  uint32_t now=millis();
  powerKey.begin(digitalRead(POWER_KEY)==LOW,now);
  for(size_t i=0;i<KEY_COUNT;++i) { pinMode(KEYS[i].pin,INPUT_PULLUP); keys[i].begin(digitalRead(KEYS[i].pin)==LOW,now); }
  clearBinding=digitalRead(39)==LOW && digitalRead(1)==LOW;
  WiFi.mode(WIFI_OFF);
  voiceBegin();
  commands=xQueueCreate(8,sizeof(Command));
  if(!commands || xTaskCreate(bluetoothWorker,"remote-ble",8192,nullptr,1,nullptr)!=pdPASS) setState(LinkState::Failed);
  Serial.println("\n[ToyDogRemote 2026-10-14 power-hold fix] BLE physical remote; one press = one action");
  if(clearBinding) Serial.println("[BIND] previous dog cleared; release both side keys");
}
void loop() {
  uint32_t now=millis();
  if(!shuttingDown) {
    PowerEvent event=powerKey.update(digitalRead(POWER_KEY)==LOW,now);
    if(event==PowerEvent::Shutdown) {
      voiceAbort();
      enqueue('b',true); shuttingDown=true; shutdownAt=now;
      Serial.println("[POWER] shutdown requested; release power key to allow physical power off");
    } else if(event==PowerEvent::Stop) {
      voiceAbort(); enqueue('q',true);
      for(size_t i=0;i<KEY_COUNT;++i) keys[i].begin(digitalRead(KEYS[i].pin)==LOW,now);
    }
    if(!shuttingDown && event==PowerEvent::None) pollKeys(now);
  }
  drawLed(now);
  if(shuttingDown && uint32_t(now-shutdownAt)>=400) {
    rgbLedWrite(LED,0,0,0); digitalWrite(POWER_HOLD,LOW);
    while(true) delay(10);
  }
  delay(5);
}
