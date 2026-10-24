#include <cassert>
#include <iostream>
#include <string>
#include "../src/actions/RollRightAction.h"
#include "reference/right_before_second_push.h"
#include "right_second_invalid.h"

static int runs=0;
static std::string logs;
static size_t capture(const uint8_t* s,size_t n) { logs.append(reinterpret_cast<const char*>(s),n); return n; }
static void drain() {
  for(int n=0;n<300;++n) {
    const int room=Console.availableForWrite(); Console.flushBudget();
    if(Console.availableForWrite()==room) break;
  }
}
struct Rig {
  Hardware h; int origin; uint32_t base;
  explicit Rig(uint32_t now,int start):origin(start),base(now) {
    WiFi.mode(WIFI_OFF); h.begin(); h.allowMotion(true); for(int i=0;i<4;++i) sample(i,0);
  }
  void sample(int i,int offset) {
    h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(origin+offset)); h.data.adcLargeJumpRejectedThisTick[i]=false;
  }
  int command(int i) const { return h.data.adcCommand[i]; }
  void braked(int i) const {
    assert(command(i)==0 && h.data.electricalPWM[i]==0);
    assert(testPWM[BoardConfig::M[i][0]]==255 && testPWM[BoardConfig::M[i][1]]==255);
  }
  template<class A> void tick(A& a,uint32_t t,uint32_t dt) { testNow=base+t; a.update(testNow,dt); assert(!a.isFault()); }
  template<class A> void enter(A& a) {
    testNow=base; a.begin(base); tick(a,1000,1000); tick(a,1600,600);
    assert(std::string(a.phase())=="PUSH-A" && command(0)==255 && command(3)==0);
    tick(a,1680,80); assert(command(3)==255);
  }
};
static void reproduce(uint32_t base,int start,char speed) {
  Rig rig(base,start); RightBeforeSecondPush old(rig.h); old.adjustSpeed(speed); assert(old.validate()); rig.enter(old);
  rig.sample(3,400); rig.tick(old,1800,120); rig.braked(3);
  // Old code cannot re-drive RB while LF has not reached its peak.
  rig.tick(old,2400,600); rig.braked(3); assert(rig.command(0)==255);
  rig.sample(0,1105); rig.tick(old,2600,200); rig.tick(old,3200,600);
  // Even once LF is ready, the old second command is in the opposite direction.
  assert(rig.command(3)==-255); old.cancel(); ++runs;
}
static void complete(uint32_t base,int start,char speed,int dropout) {
  Rig r(base,start); RollRightAction a(r.h); a.adjustSpeed(speed); assert(a.validate()); r.enter(a);
  r.sample(3,339); r.tick(a,1750,70); assert(r.command(3)==255); // First target boundary: 400-60.
  r.sample(3,400); r.tick(a,1800,50); r.braked(3);
  r.sample(3,550); r.tick(a,2399,599); r.braked(3); // Overshoot does not redefine second target.
  if(dropout==1) r.h.data.adcCandidateAcceptedThisTick[3]=false;
  if(dropout==2) r.h.data.adcLargeJumpRejectedThisTick[3]=true;
  if(dropout==3) r.h.data.adcRecoveryPending[3]=true;
  r.tick(a,2400,1);
  assert(r.command(0)==255); // LF is still below its first goal, but RB second starts independently.
  if(dropout) r.braked(3); else assert(r.command(3)==255);
  r.sample(3,600); r.tick(a,2450,50); assert(r.command(3)==255);
  assert(r.h.data.goalADC[3]==AdcMath::normalizeADC(start+400+1600));
  a.printParameters(); r.tick(a,2460,10); assert(r.command(3)==255);
  r.sample(3,1939); r.tick(a,2500,40); assert(r.command(3)==255); // 61 short of second target.
  r.sample(3,1940); r.tick(a,2510,10); r.braked(3); // 60 ADC capture boundary.
  r.sample(3,1800); r.tick(a,2550,40); r.braked(3); // Second arrival latches despite sag.
  r.sample(0,1105); r.tick(a,2600,50); r.braked(0); r.braked(3);
  r.tick(a,3199,599); r.braked(0); r.braked(3);
  r.tick(a,3200,1); assert(r.command(0)==-255); r.braked(3); // LF return never restarts/reverses RB.
  assert(r.h.data.goalADC[0]==AdcMath::normalizeADC(start+1105-1350));
  r.sample(0,1105-1350); r.tick(a,3300,100);
  assert(std::string(a.phase())=="PUSH-B"); r.braked(3);
  r.tick(a,4800,1500); assert(std::string(a.phase())=="PUSH-C");
  r.tick(a,5800,1000); assert(a.isFinished());
  a.cancel(); for(int i=0;i<4;++i) r.braked(i);
  for(int i=0;i<4;++i) r.sample(i,0);
  r.enter(a); a.cancel(); ++runs;
}
static void timeouts(uint32_t base,int start,char speed,bool dropout) {
  Rig r(base,start); RollRightAction a(r.h); a.adjustSpeed(speed); r.enter(a);
  r.sample(0,1105); r.sample(3,400); r.tick(a,1800,120); r.tick(a,2400,600);
  assert(r.command(0)==-255 && r.command(3)==255);
  r.sample(0,1105-1350); r.tick(a,2450,50); r.braked(0);
  if(dropout) r.h.data.adcCandidateAcceptedThisTick[3]=false;
  r.tick(a,4399,1949); assert(!a.isFinished());
  if(dropout) r.braked(3); else assert(r.command(3)==255);
  drain(); logs.clear(); r.tick(a,4400,1); drain();
  if(!a.isFinished() || !logs.empty()) std::cerr<<"timeout case base="<<base<<" start="<<start<<" speed="<<speed<<" dropout="<<dropout<<" finished="<<a.isFinished()<<" logs="<<logs<<"\n";
  assert(a.isFinished() && logs.empty()); for(int i=0;i<4;++i) r.braked(i);
  a.cancel(); ++runs;
}
int main() {
  Console.setSink(capture); Hardware h; h.begin();
  assert(!RightBadSecondDirection(h).validate()); assert(!RightBadSecondSpan(h).validate());
  for(uint32_t base:{0U,0xfffffc18U}) for(int start:{100,4000}) for(char speed:{'1','2','3'}) {
    reproduce(base,start,speed);
    for(int dropout=0;dropout<4;++dropout) complete(base,start,speed,dropout);
    for(bool dropout:{false,true}) timeouts(base,start,speed,dropout);
  }
  Console.setSink(nullptr);
  std::cout<<"PASS: "<<runs<<" right-stage-3 cases: old gate/opposite direction reproduced, RB 400+1600 same-direction 255 kick after own 600ms hold, independent of late LF, fixed target/overshoot, ADC/clock wrap, dropout recovery, arrival latch, silent 2s timeout, LF original return, finish/cancel/restart and invalid settings\n";
}
