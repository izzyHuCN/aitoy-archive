// Compare production pre-change and extended ROLL2 planners with identical I/O.
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include "../src/actions/FrontRollAction.h"
#include "reference/frontroll_before_tail_turn.h"
#include "frontroll_tail_zero.h"
#include "frontroll_tail_negative.h"
#include "frontroll_tail_excessive.h"

using Frame=std::array<int,8>;
using Trace=std::map<std::string,std::vector<Frame>>;
template<class Action> Trace run(uint32_t dt,char preset,uint32_t base,bool noisy) {
  Hardware h; WiFi.mode(WIFI_OFF); h.begin(); h.allowMotion(true);
  Action a(h); if(preset) a.adjustSpeed(preset); assert(a.validate());
  testNow=base; a.begin(base); Trace trace;
  for(uint32_t t=0;t<=15000;t+=dt) {
    if(t) {
      for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,noisy?int((t*97U+i*331U)%4096):BoardConfig::CENTER[i]);
      testNow=base+t; a.update(testNow,dt);
    }
    assert(!a.isFault()); Frame frame{};
    for(int i=0;i<4;++i) { frame[i]=h.data.adcCommand[i]; frame[i+4]=h.data.electricalPWM[i]; }
    trace[a.phase()].push_back(frame);
    Console.flushBudget(); if(a.isFinished()) break;
  }
  assert(a.isFinished()); a.cancel();
  for(int i=0;i<4;++i) assert(h.data.electricalPWM[i]==0);
  a.begin(testNow); assert(std::string(a.phase())=="WINDUP" && !a.isFinished()); a.cancel();
  return trace;
}
int main() {
  int cases=0;
  for(uint32_t dt:{10U,17U,45U,80U}) for(char preset:{char(0),'1','2','3'})
    for(uint32_t base:{0U,0xfffffc18U}) for(bool noisy:{false,true}) {
      const auto old=run<FrontRollBeforeTailTurn>(dt,preset,base,noisy);
      const auto current=run<FrontRollAction>(dt,preset,base,noisy);
      const auto zero=run<FrontRollZeroTailTurn>(dt,preset,base,noisy);
      assert(old==zero); // Zero extra distance restores every original output and clock.
      assert(old.size()==current.size());
      for(const auto& phase:old) if(phase.first!="ROLL2") assert(phase.second==current.at(phase.first));
      const auto& before=old.at("ROLL2"); const auto& extended=current.at("ROLL2");
      assert(extended.size()>before.size());
      const float speed=preset?ActionPolicy::SPEED_PRESETS[preset-'1']:1.0f;
      const float frontDuration=(1365.0f+4096.0f)/4500.0f*1000.0f;
      const float duration=float(extended.size())*float(dt);
      assert(duration>=frontDuration/speed-0.01f && duration<frontDuration/speed+float(dt)+0.01f);
      for(size_t j=0;j<extended.size();++j) {
        const auto& f=extended[j];
        assert(f[0]<0 && f[1]>0); // Both fronts point tailward using their physical ADC polarity.
        assert(std::abs(f[0])>=250 && std::abs(f[0])<=255 && std::abs(f[1])>=250 && std::abs(f[1])<=255);
        if(j<before.size()) {
          for(int i:{2,3,6,7}) assert(f[i]==before[j][i]); // Original rear pulse windows.
          if(float(j)*float(dt)*speed<=1365.0f/4500.0f*1000.0f-20.0f)
            for(int i:{0,1,4,5}) assert(f[i]==before[j][i]); // Same start, direction and ramp.
        } else for(int i:{2,3,6,7}) assert(f[i]==0); // Rear legs brake while fronts continue.
      }
      ++cases;
    }
  Hardware h; FrontRollNegativeTailTurn negative(h); FrontRollExcessiveTailTurn excessive(h);
  assert(!negative.validate() && !excessive.validate());
  std::cout<<"PASS: "<<cases<<" front-roll comparisons: +4096 tailward in existing ROLL2; zero restores old plan; original preceding/subsequent phases, rear pulse windows, PWM, speed/tick/noise/wrap/restart; illegal extra distances rejected\n";
}
