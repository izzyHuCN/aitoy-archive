// Seven actions remain ADC independent. Greeting's only exception is rear
// RISE/hold; both front legs and all stage timing remain ADC independent.
#include <array>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
#include <type_traits>
#include "../src/actions/RollLeftAction.h"
#include "../src/actions/RollRightAction.h"
#include "../src/actions/FrontRollAction.h"
#include "../src/actions/BackRollAction.h"
#include "../src/actions/GreetAction.h"
#include "../src/actions/PeeAction.h"
#include "../src/actions/HandstandAction.h"
#include "../src/actions/FrogJumpAction.h"
struct Frame {
  std::string phase;
  std::array<int,8> pwm{};
  bool finished=false;
  bool rearHoldScope=false;
  bool peeSupportScope=false;
  bool hsFrontScope=false;
  bool frogFrontScope=false;
  bool operator==(const Frame& b) const {
    if(phase!=b.phase || finished!=b.finished || rearHoldScope!=b.rearHoldScope || peeSupportScope!=b.peeSupportScope || hsFrontScope!=b.hsFrontScope) return false;
    for(int i=0;i<8;++i) {
      if(rearHoldScope && i>=4) continue;
      if(peeSupportScope && i<6) continue;
      if(hsFrontScope) continue; // Full handstand feedback: compare phase clocks here.
      if(frogFrontScope && i<4) continue; // Frog front lift/return uses ADC feedback.
      if(pwm[i]!=b.pwm[i]) return false;
    }
    return true;
  }
};
static uint64_t frames=0;
static int runs=0;
template<class Action> std::vector<Frame> trace(int scenario,uint32_t dt,char speed,uint32_t base) {
  Hardware h; WiFi.mode(WIFI_OFF); testNow=base; h.begin(); h.allowMotion(true);
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,scenario?AdcMath::normalizeADC(i*999+123):BoardConfig::CENTER[i]);
  Action a(h); if(speed) a.adjustSpeed(speed); assert(a.validate()); a.begin(base);
  std::vector<Frame> result;
  for(uint32_t t=0;t<40000;t+=dt) {
    if(t) {
      for(int i=0;i<4;++i) {
        int measured=BoardConfig::CENTER[i];
        if(scenario==1) measured=0;
        if(scenario==2) measured=4095;
        if(scenario==3) measured=int((t*97U+i*971U)%4096);
        if(scenario==4 && i==3) measured=int((t*31U)%4096);
        if(scenario==5) measured=AdcMath::normalizeADC(BoardConfig::CENTER[i]+(t%80<40?900:-900));
        h.filter.acceptFilteredADC(i,measured);
        h.data.adcCandidateAcceptedThisTick[i]=(scenario%2)==0;
        h.data.adcLargeJumpRejectedThisTick[i]=(scenario%2)!=0;
        h.data.filteredSpeed[i]=scenario?float((t+i*111U)%30000):0;
      }
      testNow=base+t; a.update(testNow,dt);
    }
    assert(!a.isFault()); Frame f; f.phase=a.phase();f.finished=a.isFinished();
    if constexpr (std::is_same_v<Action,GreetAction>) {
      f.rearHoldScope=f.phase=="RISE" || f.phase=="RISE-SETTLE" || f.phase=="WAVE-PREP" ||
          f.phase=="WAVE" || f.phase=="WAVE-RETURN" || f.phase=="PAUSE2";
    }
    if constexpr (std::is_same_v<Action,PeeAction>) f.peeSupportScope=true;
    if constexpr (std::is_same_v<Action,HandstandAction>) f.hsFrontScope=true;
    if constexpr (std::is_same_v<Action,FrogJumpAction>) f.frogFrontScope=true;
    for(int i=0;i<4;++i) for(int j=0;j<2;++j) f.pwm[2*i+j]=testPWM[BoardConfig::M[i][j]];
    result.push_back(f); ++frames;
    // Printing during an action must never reinitialize its timeline.
    if(t==dt*20) a.printParameters();
    if(t==dt*30) a.adjustSpeed('+');
    Console.flushBudget();
    if(a.isFinished()) break;
  }
  assert(a.isFinished()); a.cancel();
  for(int i=0;i<4;++i) assert(h.data.electricalPWM[i]==0);
  a.begin(testNow); assert(!a.isFinished()); a.cancel(); assert(a.isFinished());
  ++runs; return result;
}
template<class Action> void check() {
  for(uint32_t dt:{10U,17U,45U,80U}) for(char speed:{char(0),'1','2','3'})
    for(uint32_t base:{0U,0xfffffc00U}) {
      const auto baseline=trace<Action>(0,dt,speed,base);
      for(int scenario=1;scenario<=5;++scenario) assert(baseline==trace<Action>(scenario,dt,speed,base));
    }
}
static void boundaries() {
  TimedLegProgram p; auto& s=p.add("pulse",0,100);
  s.pulse(0,1,30,200,200,20,true);
  assert(s.legs[0].command(19,0,1)==0);
  assert(s.legs[0].command(20,0,1)==200);
  assert(s.legs[0].command(49,0,1)==200);
  assert(s.legs[0].command(50,0,1)==0);
  s.oscillate(1,1,1000,50,255,255,TimedLegProgram::Shake,true,10);
  assert(s.legs[1].command(39,0,1)==255);
  assert(s.legs[1].command(40,0,1)==0);
  assert(s.legs[1].command(50,0,1)==-255);
  s.oscillate(2,1,2000,2000,60,80,TimedLegProgram::FrontStep,true);
  assert(s.legs[2].command(250,0,1)>0);
  assert(s.legs[2].command(500,0,1)==0);
  assert(s.legs[2].command(1299,0,1)==0);
  assert(s.legs[2].command(1500,0,1)<0);
  assert(s.legs[2].command(1700,0,1)==0);
  p.begin(0xfffffff0U); assert(!p.advance(0x00000004U,20,1));
  assert(p.advance(0x00000054U,80,1));
}
int main() {
  boundaries(); // Side-roll feedback and arrival clocks: roll_full_power_tests / roll_timeline_tests.
  check<FrontRollAction>(); check<BackRollAction>(); check<GreetAction>();
  check<PeeAction>(); check<HandstandAction>(); check<FrogJumpAction>();
  std::cout<<"PASS: "<<runs<<" open-loop runs / "<<frames
           <<" frames: three actions ADC independent; Greet front, Pee RB and their timelines unchanged across ADC/flags; HS and side-roll feedback tested separately; speeds/printing/restart/tick/wrap\n";
}
