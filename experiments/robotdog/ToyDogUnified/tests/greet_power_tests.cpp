#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include "../src/actions/GreetAction.h"
#include "greet_power_variants.h"
struct Frame {
  std::string phase;
  std::array<int,4> command{};
  std::array<bool,2> lift{};
  bool control=false, stableHold=false, finished=false;
};
static bool controlled(const std::string& s) {
  return s=="RISE" || s=="RISE-SETTLE" || s=="WAVE-PREP" ||
         s=="WAVE" || s=="WAVE-RETURN" || s=="PAUSE2";
}
static uint64_t ticks=0; static int runs=0;
template<class Action> static std::vector<Frame> trace(uint32_t dt,char speed,uint32_t base,int scenario) {
  Hardware h; WiFi.mode(WIFI_OFF); testNow=base; h.begin(); h.allowMotion(true);
  const int start[4]={1881,2793,3000,2500};
  const int target[4]={1881,2793,2400,3100};
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,start[i]);
  Action a(h); if(speed) a.adjustSpeed(speed); assert(a.validate()); a.begin(base);
  std::vector<Frame> frames;
  bool inRise=false,afterRise=false,reached[2]={false,false};
  uint32_t riseEntry=0,holdEntry=0;
  for(uint32_t t=dt;t<30000 && !a.isFinished();t+=dt) {
    const std::string before=a.phase();
    if(before=="RISE" && !inRise) { inRise=true; riseEntry=t; }
    if(controlled(before) && before!="RISE" && !afterRise) { afterRise=true; holdEntry=t; }
    for(int i=0;i<4;++i) {
      int reading=start[i];
      if(i>=2 && before=="RISE") {
        const uint32_t elapsed=t-riseEntry;
        if(scenario>=1 && i==2 && elapsed>=100) {
          // Keep arrival longer than the largest tick, so every case samples it.
          reading=elapsed<240?target[i]:start[i]; reached[0]=true;
        }
        if(scenario==2 && i==3 && elapsed>=200) {
          // Cross the target, then sag: crossing switches permanently to hold.
          reading=elapsed<360?target[i]+20:start[i]; reached[1]=true;
        }
      }
      // Late or blocked rise still continues on the same target after time
      // advances, now with independently selected hold power (no stage wait).
      h.filter.acceptFilteredADC(i,reading);
    }
    if(before=="WAVE" && (t%500)<dt) h.data.adcCandidateAcceptedThisTick[3]=false;
    testNow=base+t; a.update(testNow,dt); assert(!a.isFault());
    Frame f; f.phase=a.phase(); f.control=controlled(f.phase); f.finished=a.isFinished();
    f.stableHold=afterRise && t-holdEntry>=300;
    for(int i=0;i<4;++i) {
      f.command[i]=h.data.adcCommand[i]; assert(std::abs(f.command[i])<=255);
      if(i>=2) f.lift[i-2]=f.phase=="RISE" && !reached[i-2];
    }
    frames.push_back(f); ++ticks;
    if(t==dt*25) a.printParameters();
    Console.flushBudget();
  }
  assert(a.isFinished());
  a.cancel(); for(int i=0;i<4;++i) assert(h.data.electricalPWM[i]==0);
  a.begin(testNow); a.cancel(); ++runs; return frames;
}
int main() {
  Hardware h; h.begin();
  assert(!GreetInvalidLiftMin(h).validate());
  assert(!GreetInvalidHoldMax(h).validate());
  assert(!GreetInvalidHoldMin(h).validate());
  bool differentLift[2]={false,false},differentHold[2]={false,false},earlyHold=false;
  for(uint32_t dt:{10U,17U,45U,80U}) for(char speed:{char(0),'1','2','3'})
    for(uint32_t base:{0U,0xfffff000U}) for(int scenario:{0,1,2}) {
      const auto reference=trace<GreetConfirmedReference>(dt,speed,base,scenario);
      const auto normal=trace<GreetAction>(dt,speed,base,scenario);
      const auto lift=trace<GreetLiftTunedAction>(dt,speed,base,scenario);
      const auto hold=trace<GreetHoldTunedAction>(dt,speed,base,scenario);
      assert(normal.size()==reference.size() && normal.size()==lift.size() && normal.size()==hold.size());
      for(size_t n=0;n<normal.size();++n) {
        const auto& a=normal[n]; const auto& b=lift[n]; const auto& c=hold[n];
        assert(a.phase==reference[n].phase && a.command==reference[n].command); // Defaults preserve exact outputs.
        assert(a.phase==b.phase && a.phase==c.phase && a.finished==b.finished && a.finished==c.finished);
        for(int i=0;i<2;++i) assert(a.command[i]==b.command[i] && a.command[i]==c.command[i]);
        for(int i=2;i<4;++i) {
          const int j=i-2;
          if(!a.control) assert(a.command[i]==b.command[i] && a.command[i]==c.command[i]);
          else if(a.lift[j]) {
            assert(a.command[i]==c.command[i]); // Hold tuning cannot change initial lift.
            assert(std::abs(b.command[i])<=(i==2?95:115));
            differentLift[j]|=a.command[i]!=b.command[i];
          } else {
            assert(std::abs(c.command[i])<=(i==2?70:90));
            differentHold[j]|=a.command[i]!=c.command[i];
            if(a.phase=="RISE" && a.command[i]!=c.command[i]) earlyHold=true;
            // Preserve ramp state on time-based transitions; after its short
            // transient, lift-only tuning cannot change the hold output.
            if(a.stableHold) assert(a.command[i]==b.command[i]);
          }
        }
      }
    }
  assert(differentLift[0] && differentLift[1] && differentHold[0] && differentHold[1] && earlyHold);
  std::cout<<"PASS: "<<runs<<" rear power runs / "<<ticks
           <<" ticks: confirmed greeting outputs unchanged (lift 200..220, hold 160..210); per-leg independent lift/hold caps; early arrival/crossing and sag use hold; timed late transition, stale ADC, min/max validation, restart and wrap\n";
}
