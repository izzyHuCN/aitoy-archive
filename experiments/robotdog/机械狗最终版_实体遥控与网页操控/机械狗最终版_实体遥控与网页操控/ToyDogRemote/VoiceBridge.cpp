#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <opus.h>
#include <driver/i2s_std.h>
#include <esp_heap_caps.h>
#include <esp_mac.h>
#include <esp_random.h>
#include <atomic>
#include "RemoteConfig.h"
#include "VoiceConfig.h"
#include "VoiceBridge.h"

static std::atomic<VoiceState> status{VoiceState::Disabled};
static std::atomic<int> request{0};
static std::atomic<bool> transport{false},abortWire{false};
static std::atomic<uint32_t> generation{1};
static QueueHandle_t packets=nullptr;
static StaticQueue_t packetQueueControl;
static WebSocketsClient socketClient;
static i2s_chan_handle_t mic=nullptr;
static OpusEncoder* encoder=nullptr;
static bool hello=false,listenWanted=false,micEnabled=false;
static uint32_t listenAt=0,helloAt=0,replyAt=0;
static uint16_t streamId=0,sequence=0;
static uint32_t responseGeneration=0; // Worker-owned epoch of the current utterance.
static String sessionId,extraHeaders;
static int16_t pcm[960];
static size_t pcmUsed=0;

VoiceState voiceState() { return status.load(); }
bool voicePop(VoicePacket& packet) { return packets && xQueueReceive(packets,&packet,0)==pdPASS; }
bool voicePacketCurrent(const VoicePacket& packet) { return packet.generation==generation.load(); }
bool voiceTakeAbort() { return abortWire.exchange(false); }
void voiceAbort() {
  ++generation; abortWire=true; request=2;
  if(packets) xQueueReset(packets);
}
void voiceSetTransport(bool available) {
  bool was=transport.exchange(available);
  if(was && !available) voiceAbort();
}
void voiceToggle() {
  if(!VoiceConfig::WIFI_SSID[0] || !VoiceConfig::WEBSOCKET_URL[0]) {
    Serial.println("[AI] fill VoiceConfig.h: WiFi and self-hosted WebSocket URL");
    return;
  }
  if(!transport) { Serial.println("[AI] dog audio characteristic unavailable; update dog firmware"); status=VoiceState::Error; return; }
  VoiceState current=status.load();
  if(current==VoiceState::Speaking || current==VoiceState::Thinking) voiceAbort();
  request=1;
}
static void stopMic() {
  if(micEnabled) i2s_channel_disable(mic);
  micEnabled=false; pcmUsed=0;
}
static void sendControl(const char* type,const char* state=nullptr) {
  if(!hello) return;
  JsonDocument doc;
  doc["session_id"]=sessionId; doc["type"]=type;
  if(state) { doc["state"]=state; if(strcmp(state,"start")==0) doc["mode"]="manual"; }
  String text; serializeJson(doc,text);
  socketClient.sendTXT(text);
}
static void wireError(const char* reason) {
  Serial.printf("[AI] %s\n",reason);
  ++generation; abortWire=true;
  if(packets) xQueueReset(packets);
  listenWanted=false; stopMic();
  sendControl("abort"); status=VoiceState::Error;
}
static bool queuePacket(VoicePacket& p) {
  p.generation=responseGeneration;
  if(p.generation!=generation.load()) return false;
  // Back-pressure fast TTS producers rather than dropping a long answer.
  if(!packets || xQueueSend(packets,&p,pdMS_TO_TICKS(2000))!=pdPASS) {
    if(p.generation==generation.load()) wireError("audio transport stalled; conversation aborted");
    return false;
  }
  return p.generation==generation.load();
}
static void startListen() {
  if(!hello || !transport || !mic || !encoder) { wireError("audio path is not ready"); return; }
  responseGeneration=++generation; abortWire=true; xQueueReset(packets);
  stopMic(); sendControl("abort");
  opus_encoder_ctl(encoder,OPUS_RESET_STATE);
  if(i2s_channel_enable(mic)!=ESP_OK) { wireError("microphone enable failed"); return; }
  micEnabled=true; listenWanted=false; listenAt=millis(); pcmUsed=0;
  sendControl("listen","start"); status=VoiceState::Listening;
  Serial.println("[AI] listening; press AI again to send the utterance");
}
static void handleText(uint8_t* payload,size_t length) {
  if(length>8192) { wireError("oversized server message"); return; }
  JsonDocument doc;
  if(deserializeJson(doc,payload,length)) { wireError("invalid server JSON"); return; }
  const char* type=doc["type"]|"";
  if(strcmp(type,"hello")==0) {
    if(strcmp(doc["transport"]|"","websocket") || strcmp(doc["audio_params"]["format"]|"opus","opus") ||
       (doc["audio_params"]["channels"]|1)!=1) { wireError("server requires an unsupported audio format"); return; }
    sessionId=doc["session_id"]|""; hello=true; status=VoiceState::Idle;
    if(listenWanted) startListen();
  } else if(strcmp(type,"tts")==0) {
    const char* event=doc["state"]|"";
    if(strcmp(event,"start")==0) {
      if(status!=VoiceState::Thinking || responseGeneration!=generation.load()) return;
      stopMic(); ++streamId; sequence=0;
      VoicePacket p; p.type=VoiceWire::START; p.stream=streamId;
      if(queuePacket(p)) { status=VoiceState::Speaking; replyAt=millis(); }
    } else if(strcmp(event,"stop")==0 && status==VoiceState::Speaking) {
      VoicePacket p; p.type=VoiceWire::END; p.stream=streamId;
      if(queuePacket(p)) status=VoiceState::Idle;
    } else if(strcmp(event,"sentence_start")==0) Serial.printf("[AI reply] %s\n",doc["text"]|"");
  } else if(strcmp(type,"stt")==0) Serial.printf("[ASR] %s\n",doc["text"]|"");
  else if(strcmp(type,"alert")==0) Serial.printf("[AI alert] %s\n",doc["message"]|"");
}
static void handleBinary(uint8_t* payload,size_t length) {
  if(status!=VoiceState::Speaking) return;
  if(length==0 || length>VoiceWire::MAX_OPUS) { wireError("invalid Opus frame length"); return; }
  int samples=opus_packet_get_nb_samples(payload,length,24000);
  if(samples<=0 || samples>2880) { wireError("invalid Opus packet duration"); return; }
  VoicePacket p; p.type=VoiceWire::DATA; p.stream=streamId; p.sequence=sequence++;
  p.length=uint16_t(length); p.durationMs=uint16_t(samples/24);
  memcpy(p.data,payload,length); queuePacket(p); replyAt=millis();
}
static uint8_t fragmented[8192];
static size_t fragmentedUsed=0;
static bool fragmentedBinary=false;
static void onSocket(WStype_t type,uint8_t* payload,size_t length) {
  switch(type) {
    case WStype_CONNECTED:
      hello=false; helloAt=millis();
      socketClient.sendTXT("{\"type\":\"hello\",\"version\":1,\"transport\":\"websocket\",\"audio_params\":{\"format\":\"opus\",\"sample_rate\":16000,\"channels\":1,\"frame_duration\":60}}");
      break;
    case WStype_DISCONNECTED:
      hello=false; stopMic(); ++generation; abortWire=true; xQueueReset(packets);
      if(status!=VoiceState::Disabled) status=VoiceState::Error;
      break;
    case WStype_TEXT: handleText(payload,length); break;
    case WStype_BIN: handleBinary(payload,length); break;
    case WStype_FRAGMENT_TEXT_START:
    case WStype_FRAGMENT_BIN_START:
      fragmentedUsed=0; fragmentedBinary=type==WStype_FRAGMENT_BIN_START;
      if(length>sizeof(fragmented)) { wireError("oversized fragmented message"); break; }
      memcpy(fragmented,payload,length); fragmentedUsed=length; break;
    case WStype_FRAGMENT:
    case WStype_FRAGMENT_FIN:
      if(length>sizeof(fragmented)-fragmentedUsed) { fragmentedUsed=0; wireError("oversized fragmented message"); break; }
      memcpy(fragmented+fragmentedUsed,payload,length); fragmentedUsed+=length;
      if(type==WStype_FRAGMENT_FIN) {
        if(fragmentedBinary) handleBinary(fragmented,fragmentedUsed); else handleText(fragmented,fragmentedUsed);
        fragmentedUsed=0;
      }
      break;
    default: break;
  }
}
static bool initMic() {
  int error=0; encoder=opus_encoder_create(16000,1,OPUS_APPLICATION_VOIP,&error);
  if(!encoder || error!=OPUS_OK) return false;
  opus_encoder_ctl(encoder,OPUS_SET_BITRATE(16000));
  opus_encoder_ctl(encoder,OPUS_SET_COMPLEXITY(3));
  opus_encoder_ctl(encoder,OPUS_SET_VBR(0));
  i2s_chan_config_t chan=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
  chan.dma_desc_num=6; chan.dma_frame_num=240;
  if(i2s_new_channel(&chan,nullptr,&mic)!=ESP_OK) return false;
  i2s_std_config_t cfg={};
  cfg.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(16000);
  cfg.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,I2S_SLOT_MODE_MONO);
  cfg.slot_cfg.slot_mask=I2S_STD_SLOT_LEFT;
  cfg.gpio_cfg.mclk=I2S_GPIO_UNUSED;
  cfg.gpio_cfg.bclk=gpio_num_t(RemoteConfig::MIC_SCK); cfg.gpio_cfg.ws=gpio_num_t(RemoteConfig::MIC_WS);
  cfg.gpio_cfg.dout=I2S_GPIO_UNUSED; cfg.gpio_cfg.din=gpio_num_t(RemoteConfig::MIC_SD);
  return i2s_channel_init_std_mode(mic,&cfg)==ESP_OK;
}
static void capture() {
  int32_t raw[160]; size_t bytes=0;
  esp_err_t result=i2s_channel_read(mic,raw,sizeof(raw),&bytes,10);
  if(result!=ESP_OK && result!=ESP_ERR_TIMEOUT) { wireError("I2S microphone read failed"); return; }
  for(size_t i=0;i<bytes/sizeof(raw[0]);++i) {
    int32_t value=(raw[i]>>16)*VoiceConfig::MIC_GAIN;
    pcm[pcmUsed++]=int16_t(value>32767?32767:(value<-32768?-32768:value));
    if(pcmUsed==960) {
      uint8_t encoded[200];
      int length=opus_encode(encoder,pcm,960,encoded,sizeof(encoded)); pcmUsed=0;
      if(length<=0 || !socketClient.sendBIN(encoded,size_t(length))) { wireError("microphone upload failed"); return; }
    }
  }
}
static void worker(void*) {
  if(!initMic()) { status=VoiceState::Error; Serial.println("[AI] microphone/Opus initialization failed"); vTaskDelete(nullptr); return; }
  String url=VoiceConfig::WEBSOCKET_URL;
  bool secure=url.startsWith("wss://");
  if(!secure && !url.startsWith("ws://")) { status=VoiceState::Error; Serial.println("[AI] use ws:// or wss:// WebSocket URL"); vTaskDelete(nullptr); return; }
  if(secure && !VoiceConfig::ROOT_CA[0]) { status=VoiceState::Error; Serial.println("[AI] wss requires ROOT_CA in VoiceConfig.h"); vTaskDelete(nullptr); return; }
  int offset=secure?6:5, slash=url.indexOf('/',offset);
  String authority=slash<0?url.substring(offset):url.substring(offset,slash);
  String path=slash<0?String("/"):url.substring(slash);
  int colon=authority.indexOf(':'); uint16_t port=secure?443:80;
  String host=authority;
  if(colon>=0) { long parsed=authority.substring(colon+1).toInt(); if(parsed<1 || parsed>65535) { status=VoiceState::Error; vTaskDelete(nullptr); return; } port=uint16_t(parsed); host=authority.substring(0,colon); }
  if(host.length()==0 || host.indexOf('@')>=0 || String(VoiceConfig::TOKEN).indexOf('\n')>=0 || String(VoiceConfig::TOKEN).indexOf('\r')>=0) { status=VoiceState::Error; vTaskDelete(nullptr); return; }
  uint8_t mac[6]; esp_read_mac(mac,ESP_MAC_WIFI_STA);
  char deviceId[18]; snprintf(deviceId,sizeof(deviceId),"%02x:%02x:%02x:%02x:%02x:%02x",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
  Preferences prefs; bool nvs=prefs.begin("voice-id",false);
  String uuid=nvs?prefs.getString("uuid",""):String();
  if(!uuid.length()) {
    uint8_t random[16]; esp_fill_random(random,sizeof(random)); random[6]=(random[6]&15)|64; random[8]=(random[8]&63)|128;
    char buf[37]; snprintf(buf,sizeof(buf),"%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",random[0],random[1],random[2],random[3],random[4],random[5],random[6],random[7],random[8],random[9],random[10],random[11],random[12],random[13],random[14],random[15]);
    uuid=buf; if(nvs) prefs.putString("uuid",uuid);
  }
  if(nvs) prefs.end();
  Serial.printf("[AI DEVICE] Device-Id=%s Client-Id=%s\n",deviceId,uuid.c_str());
  extraHeaders=String("Protocol-Version: 1\r\nDevice-Id: ")+deviceId+"\r\nClient-Id: "+uuid+"\r\n";
  if(VoiceConfig::TOKEN[0]) extraHeaders+=String("Authorization: Bearer ")+VoiceConfig::TOKEN+"\r\n";
  socketClient.onEvent(onSocket); socketClient.setExtraHeaders(extraHeaders.c_str());
  socketClient.setReconnectInterval(3000);
  // WiFi runs on the remote only. The dog's ADC2/WiFi interlock is untouched.
  WiFi.mode(WIFI_STA); WiFi.begin(VoiceConfig::WIFI_SSID,VoiceConfig::WIFI_PASSWORD);
  if(secure) configTime(0,0,"ntp.aliyun.com","pool.ntp.org");
  status=VoiceState::Connecting;
  bool socketStarted=false;
  uint32_t wifiLastOnline=millis();
  for(;;) {
    int event=request.exchange(0);
    if(event==2) { listenWanted=false; stopMic(); sendControl("abort"); status=VoiceState::Idle; }
    else if(event==1 && transport) {
      if(status==VoiceState::Listening) {
        // Pad and send the final partial frame before listen.stop.
        if(pcmUsed) { while(pcmUsed<960) pcm[pcmUsed++]=0; uint8_t encoded[200]; int n=opus_encode(encoder,pcm,960,encoded,sizeof(encoded)); if(n>0) socketClient.sendBIN(encoded,n); }
        stopMic(); sendControl("listen","stop"); replyAt=millis(); status=VoiceState::Thinking;
      } else if(hello) startListen();
      else { listenWanted=true; status=VoiceState::Connecting; }
    }
    if(WiFi.status()==WL_CONNECTED) {
      wifiLastOnline=millis();
      if(!socketStarted && (!secure || time(nullptr)>1700000000)) {
        if(secure) socketClient.beginSslWithCA(host.c_str(),port,path.c_str(),VoiceConfig::ROOT_CA,"");
        else socketClient.begin(host,port,path,"");
        socketStarted=true;
      }
      socketClient.loop();
      if(micEnabled) capture();
      uint32_t now=millis();
      if(micEnabled && uint32_t(now-listenAt)>=VoiceConfig::MAX_LISTEN_MS) { stopMic(); sendControl("listen","stop"); replyAt=now; status=VoiceState::Thinking; }
      if(socketClient.isConnected() && !hello && uint32_t(now-helloAt)>10000) { socketClient.disconnect(); wireError("server hello timeout"); }
      if((status==VoiceState::Thinking || status==VoiceState::Speaking) && uint32_t(now-replyAt)>60000) wireError("server response timeout");
    } else if(micEnabled || status==VoiceState::Thinking || status==VoiceState::Speaking) {
      hello=false; wireError("WiFi disconnected");
      if(socketStarted) socketClient.disconnect();
    } else if(status==VoiceState::Connecting && uint32_t(millis()-wifiLastOnline)>20000) {
      hello=false; wireError("WiFi connection timeout; check SSID/password");
      if(socketStarted) socketClient.disconnect();
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}
void voiceBegin() {
  if(!VoiceConfig::WIFI_SSID[0] || !VoiceConfig::WEBSOCKET_URL[0]) {
    Serial.println("[AI] server address intentionally empty; configure VoiceConfig.h later"); return;
  }
  constexpr size_t capacity=64;
  auto memory=static_cast<uint8_t*>(heap_caps_malloc(capacity*sizeof(VoicePacket),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
  if(!memory) { status=VoiceState::Error; Serial.println("[AI] OPI PSRAM required for voice buffer"); return; }
  packets=xQueueCreateStatic(capacity,sizeof(VoicePacket),memory,&packetQueueControl);
  if(!packets || xTaskCreate(worker,"remote-voice",32768,nullptr,1,nullptr)!=pdPASS) status=VoiceState::Error;
}
