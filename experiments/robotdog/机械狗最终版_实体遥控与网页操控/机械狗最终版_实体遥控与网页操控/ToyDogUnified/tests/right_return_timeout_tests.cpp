#include <cassert>
#include <iostream>
#include <string>
#include "../src/actions/RollRightAction.h"
#include "right_return_invalid.h"

static int runs=0;
static std::string logs;
static size_t capture(const uint8_t* s,size_t n) { logs.append(reinterpret_cast<const char*>(s),n); return n; }
static void drain() {
  for(int n=0;n<300;++n) { const int room=Console.availableForWrite(); Console.flushBudget(); if(Console.availableForWrite()==room) break; }
}
struct Rig {
  Hardware h; int origin; uint32_t base;
  Rig(uint32_t now,int start):origin(start),base(now) {
    WiFi.mode(WIFI_OFF); h.begin(); h.allowMotion(true); for(int i=0;i<4;++i) sample(i,0);
  }
  void sample(int i,int offset) {
    h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(origin+offset)); h.data.adcLargeJumpRejectedThisTick[i]=false;
  }
  void bad(int mode) {
    if(mode==1) h.data.adcCandidateAcceptedThisTick[3]=false;
    if(mode==2) h.data.adcLargeJumpRejectedThisTick[3]=true;
    if(mode==3) h.data.adcRecoveryPending[3]=true;
  }
  int command(int i) const { return h.data.adcCommand[i]; }
  void brake(int i) const {
    assert(command(i)==0 && h.data.electricalPWM[i]==0);
    assert(testPWM[BoardConfig::M[i][0]]==255 && testPWM[BoardConfig::M[i][1]]==255);
  }
  void tick(RollRightAction& a,uint32_t t,uint32_t dt) { testNow=base+t; a.update(testNow,dt); assert(!a.isFault()); }
  void enter(RollRightAction& a) {
    testNow=base; a.begin(base); tick(a,1000,1000); tick(a,1600,600);
    assert(std::string(a.phase())=="PUSH-A" && command(0)==255 && command(3)==0);
    tick(a,1680,80); assert(command(3)==255);
  }
  void finish(RollRightAction& a,uint32_t stageB) {
    assert(!a.isFinished() && std::string(a.phase())=="PUSH-B"); brake(0); brake(3);
    tick(a,stageB+1500,1500); assert(std::string(a.phase())=="PUSH-C");
    tick(a,stageB+2500,1000); assert(a.isFinished() && !a.isFault());
    a.cancel(); for(int i=0;i<4;++i) brake(i);
    for(int i=0;i<4;++i) sample(i,0);
    enter(a); a.cancel(); ++runs;
  }
};
static void arrival(uint32_t base,int origin,char speed,int mode) {
  Rig r(base,origin); RollRightAction a(r.h); a.adjustSpeed(speed); assert(a.validate()); r.enter(a);
  r.sample(3,339); r.tick(a,1750,70); assert(r.command(3)==255);
  r.sample(3,400); r.tick(a,1800,50); r.brake(3);
  r.sample(3,550); r.tick(a,2399,599); r.brake(3);
  r.bad(mode); r.tick(a,2400,1);
  assert(r.command(0)==255); // LF not arrived: RB still starts reverse independently.
  if(mode) r.brake(3); else assert(r.command(3)==-255);
  r.sample(3,400); r.tick(a,2450,50); assert(r.command(3)==-255);
  assert(r.h.data.goalADC[3]==AdcMath::normalizeADC(origin+400-1600));
  a.printParameters(); r.tick(a,2460,10); assert(r.command(3)==-255);
  r.sample(3,-1139); r.tick(a,2500,40); assert(r.command(3)==-255); // 61 short.
  r.sample(3,-1140); r.tick(a,2510,10); r.brake(3); // 60 ADC arrival boundary.
  r.sample(3,-1000); r.tick(a,2550,40); r.brake(3); // Return arrival latches.
  r.sample(0,1105); r.tick(a,2600,50); r.brake(0);
  r.tick(a,3199,599); r.brake(0); r.brake(3);
  r.tick(a,3200,1); assert(r.command(0)==-255); r.brake(3);
  assert(r.h.data.goalADC[0]==AdcMath::normalizeADC(origin+1105-1350));
  r.sample(0,-245); r.tick(a,3300,100); r.finish(a,3300);
}
static void bothTimeout(uint32_t base,int origin,char speed,int mode) {
  Rig r(base,origin); RollRightAction a(r.h); a.adjustSpeed(speed); r.enter(a); r.bad(mode);
  drain(); logs.clear();
  r.tick(a,5599,3919); assert(r.command(0)==255);
  if(mode) r.brake(3); else assert(r.command(3)==255);
  r.tick(a,5600,1); assert(!a.isFinished() && r.command(0)==-255); // LF deadline also cannot abort RB.
  r.tick(a,5679,79); if(mode) r.brake(3); else assert(r.command(3)==255);
  r.tick(a,5680,1); // RB 80ms delay + 4s allowance: reverse immediately, no 600ms pause.
  assert(!a.isFinished() && std::string(a.phase())=="PUSH-A");
  assert(r.h.data.goalADC[3]==AdcMath::normalizeADC(origin+400-1600));
  if(mode) r.brake(3); else assert(r.command(3)==-255);
  r.sample(3,0); r.tick(a,5800,120); assert(r.command(3)==-255); // Recovery uses the fixed target.
  r.tick(a,7599,1799); assert(r.command(0)==-255 && r.command(3)==-255);
  r.tick(a,7600,1); r.brake(0); assert(r.command(3)==-255 && !a.isFinished());
  r.tick(a,7679,79); assert(r.command(3)==-255);
  r.tick(a,7680,1); r.brake(3); drain(); assert(logs.empty());
  r.finish(a,7680); // Both return timeouts continue PUSH-B/C, never end at PUSH-A.
}
static void oneEarly(uint32_t base,int origin,char speed,bool rearEarly) {
  Rig r(base,origin); RollRightAction a(r.h); a.adjustSpeed(speed); r.enter(a);
  r.sample(rearEarly?3:0,rearEarly?400:1105); r.tick(a,1800,120);
  if(rearEarly) {
    r.tick(a,2400,600); assert(r.command(3)==-255 && r.command(0)==255);
    r.sample(3,-1200); r.tick(a,2500,100); r.brake(3);
    r.tick(a,5600,3100); assert(r.command(0)==-255 && !a.isFinished()); r.brake(3);
    r.tick(a,7600,2000); r.finish(a,7600);
  } else {
    r.tick(a,5600,3800); r.brake(0); assert(r.command(3)==255 && !a.isFinished());
    r.tick(a,5680,80); assert(r.command(3)==-255); r.brake(0);
    r.tick(a,6279,599); r.brake(0);
    r.tick(a,6280,1); assert(r.command(0)==-255 && r.command(3)==-255);
    r.tick(a,7680,1400); r.brake(3); assert(!a.isFinished() && r.command(0)==-255);
    r.tick(a,8280,600); r.finish(a,8280);
  }
}
static void neverReady(uint32_t base,int origin,char speed) {
  Rig r(base,origin); RollRightAction a(r.h); a.adjustSpeed(speed); testNow=base; a.begin(base);
  r.tick(a,1000,1000); r.h.filter.resetAdcFilters(); r.tick(a,1600,600);
  assert(std::string(a.phase())=="PUSH-A"); r.brake(0); r.brake(3);
  r.tick(a,5600,4000); r.brake(0); r.brake(3);
  r.tick(a,5680,80); r.brake(0); r.brake(3);
  r.tick(a,7600,1920); r.brake(0); r.brake(3);
  r.tick(a,7680,80); r.finish(a,7680);
}
int main() {
  Console.setSink(capture); Hardware h; h.begin();
  assert(!RightBadReturnDirection(h).validate()); assert(!RightBadReturnSpan(h).validate()); assert(!RightBadReturnTime(h).validate());
  for(uint32_t base:{0U,0xfffffc18U}) for(int origin:{100,4000}) for(char speed:{'1','2','3'}) {
    for(int mode=0;mode<4;++mode) { arrival(base,origin,speed,mode); bothTimeout(base,origin,speed,mode); }
    for(bool rearEarly:{false,true}) oneEarly(base,origin,speed,rearEarly);
    neverReady(base,origin,speed);
  }
  Console.setSink(nullptr);
  std::cout<<"PASS: "<<runs<<" right reverse-return cases: arrival early stop/600ms hold, delayed RB 4s kick timeout immediately reverses, 2s return timeout continues PUSH-B/C, independent of LF timeout, fixed targets/overshoot, ADC dropout/recovery/never-ready, arrival latches, silent limits, speed/millis wrap, restart and invalid settings\n";
}
