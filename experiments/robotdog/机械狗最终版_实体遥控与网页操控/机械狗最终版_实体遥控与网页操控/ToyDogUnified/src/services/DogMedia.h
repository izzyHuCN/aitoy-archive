#pragma once
#include <Arduino.h>
#include <BLEService.h>
#include <BLECharacteristic.h>
#include <Adafruit_NeoPixel.h>
#include <driver/i2s_std.h>
#include <esp_heap_caps.h>
#include <opus.h>
#include <atomic>
#include "VoiceWire.h"

// Mainboard U2 NS4168, U1 ESP32-S3: pin35/34/33/32 = IO42/41/40/39.
// U1 pin18 IO10 -> CN5 -> three daisy-chained WS2812 LEDs. LED4 is a power LED.
namespace DogMediaConfig {
constexpr uint8_t BCLK=42,WS=41,DATA=40,AMP_CTRL=39,LIGHT=10,LED_COUNT=3;
constexpr int SAMPLE_RATE=24000,VOLUME_PERCENT=35;
}
class DogMedia {
 public:
  DogMedia():pixels(DogMediaConfig::LED_COUNT,DogMediaConfig::LIGHT,NEO_GRB+NEO_KHZ800),callback(*this) {}
  void begin() {
    pinMode(DogMediaConfig::AMP_CTRL,OUTPUT);
    digitalWrite(DogMediaConfig::AMP_CTRL,LOW);
    pixels.begin(); pixels.clear(); pixels.show();
    constexpr size_t capacity=16;
    auto memory=static_cast<uint8_t*>(heap_caps_malloc(capacity*sizeof(Frame),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!memory) { Serial.println("[AUDIO] OPI PSRAM required; lights and actions remain available"); return; }
    queue=xQueueCreateStatic(capacity,sizeof(Frame),memory,&queueControl);
    if(!queue || xTaskCreate(task,"dog-audio",32768,this,1,nullptr)!=pdPASS) { Serial.println("[AUDIO] task allocation failed"); return; }
  }
  void attach(BLEService* service) {
    audioCharacteristic=service->createCharacteristic(VoiceWire::UUID,BLECharacteristic::PROPERTY_WRITE|BLECharacteristic::PROPERTY_READ);
    auto rx=audioCharacteristic;
    rx->setValue(audioReady?"READY":"ERROR");
    rx->setCallbacks(&callback);
  }
  bool consumeCommand(uint8_t value) {
    if(value=='c') { ++lightPending; return true; }
    return false;
  }
  void abort() { ++generation; receiving=false; }
  void setUploadBlocked(bool blocked) { allowed=!blocked; if(blocked) abort(); }
  void update(bool uploading) {
    if(audioCharacteristic && audioReady!=lastAudioReady) {
      lastAudioReady=audioReady; audioCharacteristic->setValue(lastAudioReady?"READY":"ERROR");
    }
    if(uploading) allowed=false;
    if(uploading && receiving) abort();
    unsigned changes=lightPending.exchange(0);
    if(changes) lightMode=(lightMode+changes)%4;
    uint32_t color=0;
    if(lightMode==1) color=pixels.Color(30,30,30);
    else if(lightMode==2) color=pixels.Color(0,30,30);
    else if(lightMode==3) { unsigned c=millis()/600%3; color=pixels.Color(c==0?30:0,c==1?30:0,c==2?30:0); }
    if(color!=lastColor) { for(uint8_t i=0;i<DogMediaConfig::LED_COUNT;++i) pixels.setPixelColor(i,color); pixels.show(); lastColor=color; }
  }
 private:
  struct Frame {
    uint32_t generation=0;
    uint16_t length=0;
    uint8_t type=0;
    uint8_t bytes[VoiceWire::MAX_OPUS]={};
  };
  QueueHandle_t queue=nullptr;
  BLECharacteristic* audioCharacteristic=nullptr;
  bool lastAudioReady=false;
  StaticQueue_t queueControl;
  std::atomic<uint32_t> generation{1},lastReceive{0};
  std::atomic<bool> receiving{false},allowed{true},audioReady{false};
  std::atomic<unsigned> lightPending{0};
  uint8_t lightMode=0;
  uint32_t lastColor=UINT32_MAX;
  Adafruit_NeoPixel pixels;
  VoiceWire::Assembler assembler;
  uint16_t stream=0;
  class Callback final : public BLECharacteristicCallbacks {
    DogMedia& owner;
   public:
    explicit Callback(DogMedia& media):owner(media) {}
    void onWrite(BLECharacteristic* characteristic) override {
      String value=characteristic->getValue();
      owner.receive(reinterpret_cast<const uint8_t*>(value.c_str()),value.length());
      characteristic->setValue(owner.audioReady?"READY":"ERROR");
    }
  } callback;
  void receive(const uint8_t* p,size_t size) {
    if(size<3) return;
    if(p[0]==VoiceWire::ABORT) { abort(); assembler.abort(); return; }
    if(!queue || !audioReady || !allowed) return;
    uint16_t id=VoiceWire::read16(p+1);
    Frame frame;
    if(p[0]==VoiceWire::START && size==3) {
      abort(); xQueueReset(queue); stream=id; assembler.start(id); receiving=true;
      frame.type=VoiceWire::START;
    } else if(p[0]==VoiceWire::END && size==3 && receiving && id==stream) {
      frame.type=VoiceWire::END; receiving=false; assembler.abort();
    } else if(p[0]==VoiceWire::DATA && receiving && id==stream) {
      lastReceive=millis();
      if(!assembler.feed(p,size,millis())) return;
      frame.type=VoiceWire::DATA; frame.length=uint16_t(assembler.size());
      memcpy(frame.bytes,assembler.data(),frame.length);
    } else return;
    frame.generation=generation.load(); lastReceive=millis();
    if(xQueueSend(queue,&frame,0)!=pdPASS) { abort(); Serial.println("[AUDIO] buffer overflow; speech aborted"); }
  }
  static void task(void* context) { static_cast<DogMedia*>(context)->playback(); }
  void playback() {
    int error=0;
    OpusDecoder* decoder=opus_decoder_create(DogMediaConfig::SAMPLE_RATE,1,&error);
    i2s_chan_handle_t output=nullptr;
    i2s_chan_config_t channel=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
    channel.dma_desc_num=4; channel.dma_frame_num=240;
    channel.auto_clear_after_cb=true;
    if(!decoder || error!=OPUS_OK || i2s_new_channel(&channel,&output,nullptr)!=ESP_OK) {
      Serial.println("[AUDIO] decoder/I2S allocation failed"); vTaskDelete(nullptr); return;
    }
    i2s_std_config_t cfg={};
    cfg.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(DogMediaConfig::SAMPLE_RATE);
    cfg.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);
    cfg.gpio_cfg.mclk=I2S_GPIO_UNUSED; cfg.gpio_cfg.bclk=gpio_num_t(DogMediaConfig::BCLK);
    cfg.gpio_cfg.ws=gpio_num_t(DogMediaConfig::WS); cfg.gpio_cfg.dout=gpio_num_t(DogMediaConfig::DATA); cfg.gpio_cfg.din=I2S_GPIO_UNUSED;
    if(i2s_channel_init_std_mode(output,&cfg)!=ESP_OK || i2s_channel_enable(output)!=ESP_OK) {
      Serial.println("[AUDIO] I2S initialization failed"); vTaskDelete(nullptr); return;
    }
    // Keep large PCM buffers off the task stack; Opus uses temporary stack space.
    constexpr size_t stereoBytes=5760*sizeof(int16_t);
    auto mono=static_cast<int16_t*>(heap_caps_malloc(2880*sizeof(int16_t),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    auto stereo=static_cast<int16_t*>(heap_caps_malloc(stereoBytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!mono || !stereo) {
      heap_caps_free(mono); heap_caps_free(stereo); opus_decoder_destroy(decoder);
      i2s_channel_disable(output); i2s_del_channel(output);
      Serial.println("[AUDIO] PCM buffer allocation failed"); vTaskDelete(nullptr); return;
    }
    audioReady=true;
    uint32_t current=0;
    bool enabled=false;
    auto clearDma=[&]() {
      digitalWrite(DogMediaConfig::AMP_CTRL,LOW);
      i2s_channel_disable(output);
      memset(stereo,0,stereoBytes); size_t loaded=0;
      i2s_channel_preload_data(output,stereo,stereoBytes,&loaded);
      i2s_channel_enable(output);
    };
    for(;;) {
      if(current!=generation.load() || !allowed || uint32_t(millis()-lastReceive.load())>4000) {
        digitalWrite(DogMediaConfig::AMP_CTRL,LOW); enabled=false;
        if(current!=generation.load()) { clearDma(); current=generation.load(); }
      }
      Frame frame;
      if(xQueueReceive(queue,&frame,pdMS_TO_TICKS(20))!=pdPASS) continue;
      if(frame.generation!=generation.load() || !allowed) continue;
      if(frame.type==VoiceWire::START) {
        if(current!=frame.generation) clearDma();
        current=frame.generation; opus_decoder_ctl(decoder,OPUS_RESET_STATE);
        // HIGH selects NS4168's right I2S channel. Both channels receive the same PCM.
        digitalWrite(DogMediaConfig::AMP_CTRL,HIGH); enabled=true;
      } else if(frame.type==VoiceWire::END) {
        // Drain the DMA tail before muting, and allow interruption during the drain.
        uint32_t start=millis();
        while(uint32_t(millis()-start)<60 && frame.generation==generation.load()) vTaskDelay(pdMS_TO_TICKS(5));
        digitalWrite(DogMediaConfig::AMP_CTRL,LOW); enabled=false;
      } else if(frame.type==VoiceWire::DATA && frame.generation==current) {
        // A slow TTS sentence can follow several seconds of silence in the same stream.
        if(!enabled) { digitalWrite(DogMediaConfig::AMP_CTRL,HIGH); enabled=true; }
        int samples=opus_decode(decoder,frame.bytes,frame.length,mono,2880,0);
        if(samples<0) { abort(); Serial.println("[AUDIO] malformed Opus frame"); continue; }
        for(int i=0;i<samples;++i) stereo[2*i]=stereo[2*i+1]=int16_t(int32_t(mono[i])*DogMediaConfig::VOLUME_PERCENT/100);
        // Bounded writes in 10ms slices keep abort/mute responsive.
        size_t offset=0,total=size_t(samples)*4;
        while(offset<total && current==generation.load() && allowed) {
          size_t written=0,chunk=std::min(total-offset,size_t(960));
          esp_err_t result=i2s_channel_write(output,reinterpret_cast<uint8_t*>(stereo)+offset,chunk,&written,20);
          offset+=written;
          if(result!=ESP_OK && result!=ESP_ERR_TIMEOUT) { abort(); break; }
          if(result==ESP_ERR_TIMEOUT && !written) { abort(); break; }
        }
      }
    }
  }
};
inline DogMedia dogMedia;
