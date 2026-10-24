// Actual restored driver/filter/reset and 12 actions. Plants are software models.
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include <type_traits>
#include "../src/actions/ForwardAction.h"
#include "../src/actions/BackwardAction.h"
#include "../src/actions/TurnLeftAction.h"
#include "../src/actions/TurnRightAction.h"
#include "../src/actions/RollLeftAction.h"
#include "../src/actions/RollRightAction.h"
#include "../src/actions/FrontRollAction.h"
#include "../src/actions/BackRollAction.h"
#include "../src/actions/GreetAction.h"
#include "../src/actions/PeeAction.h"
#include "../src/actions/HandstandAction.h"
#include "../src/actions/FrogJumpAction.h"
struct TimeControlProbe {
  static const LegTimePlan& plan(const ActionSupport& a, int i) { return a.legTime[i]; }
};
using History = std::vector<std::pair<std::string,uint32_t>>;
static uint64_t ticks=0;
static int cases=0;
static void curves() {
  LegTimePlan a,b;
  a.set(4000,4500,100,20,true,1); b.set(2000,1000,200,0,false,-1);
  assert(!a.active(19) && a.goal(20)==4000 && a.goal(70)==4250 && a.goal(120)==4500);
  assert(a.goal(500)==4500 && a.direction()==1);
  assert(b.goal(100)==1500 && b.goal(200)==1000 && b.direction()==-1);
  a.set(100,200,0,50); assert(a.goal(49)==100 && a.goal(50)==200);
  a.set(200,100,100,0,false,1); assert(a.direction()==1); // no inferred route flip
}
template<class Action>
static History run(uint32_t dt, char preset, uint32_t base, int scenario) {
  Hardware h; WiFi.mode(WIFI_OFF); h.begin(); h.allowMotion(true);
  float position[4],velocity[4]{};
  for(int i=0;i<4;++i) {
    position[i]=float(BoardConfig::CENTER[i]); testAnalog[i]=BoardConfig::CENTER[i];
    h.filter.acceptFilteredADC(i,BoardConfig::CENTER[i]);
  }
  Action a(h); if(preset) a.adjustSpeed(preset); assert(a.validate());
  testNow=base; a.begin(testNow);
  History history{{a.phase(),0}};
  uint32_t elapsed=0;
  for(elapsed=dt;elapsed<=45000 && !a.isFinished();elapsed+=dt) {
    const std::string before=a.phase();
    for(int i=0;i<4;++i) {
      const int pwm=h.data.electricalPWM[i];
      const bool blocked=scenario==0 || (scenario==2 && i<2) || (scenario==3 && i==3);
      const float friction=scenario==1?40.0f:120.0f;
      const float effort=blocked?0.0f:std::max(0.0f,float(std::abs(pwm))-friction)*(pwm<0?-1:1);
      velocity[i]+=(effort*30.0f-velocity[i])*float(dt)/(40.0f+float(dt));
      position[i]+=velocity[i]*float(dt)/1000.0f;
      int measured=AdcMath::normalizeADC(int(std::lround(position[i])));
      if(scenario==4) measured=AdcMath::normalizeADC(BoardConfig::CENTER[i]+int((elapsed*37U+i*311U)%2048U)-1024);
      if(scenario==5) measured=AdcMath::normalizeADC(int(std::lround(TimeControlProbe::plan(a,i).to)));
      testAnalog[i]=measured;
    }
    testNow=base+elapsed; h.filter.sampleAll(); a.update(testNow,dt);
    assert(!a.isFault());
    for(int i=0;i<4;++i) assert(std::abs(h.data.electricalPWM[i])<=255);
    if constexpr (std::is_same_v<Action,RollLeftAction> || std::is_same_v<Action,RollRightAction>) {
      if(before==a.phase()) {
        for(int i=0;i<4;++i) {
          const bool right=std::is_same_v<Action,RollRightAction>;
          const int role=i^(right?1:0);
          const bool moving=before=="TIP" || (before=="INERTIA" && (role==0||role==3)) ||
              (before=="PUSH-A" && (role==1||role==2)) || (before=="PUSH-B" && role==0) ||
              (before=="PUSH-C" && (role==1||role==3));
          if(moving) assert(h.data.electricalPWM[i]*TimeControlProbe::plan(a,i).direction()>=0);
        }
      }
    }
    if(before!=a.phase()) history.emplace_back(a.phase(),elapsed);
    Console.flushBudget(); ++ticks;
  }
  if(!a.isFinished()) std::cerr<<"Unfinished "<<a.name()<<" "<<a.phase()<<" scenario="<<scenario<<"\n";
  assert(a.isFinished()); history.emplace_back("FINISHED",elapsed-dt);
  a.cancel(); for(int i=0;i<4;++i) assert(h.data.electricalPWM[i]==0);
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,BoardConfig::CENTER[i]);
  a.begin(testNow); assert(!a.isFinished());
  testNow+=500; a.update(testNow,500); assert(!a.isFault()); // real delayed tick
  a.cancel(); assert(a.isFinished());
  ++cases; return history;
}
template<class Action>
static void check() {
  for(uint32_t dt:{10U,17U,45U,80U}) for(char speed:{char(0),'1','2','3'})
    for(uint32_t base:{0U,0xfffff800U}) {
      History baseline=run<Action>(dt,speed,base,0);
      for(int scenario=1;scenario<=5;++scenario) {
        History other=run<Action>(dt,speed,base,scenario);
        if(other!=baseline) {
          for(auto& e:baseline) std::cerr<<"blocked "<<e.first<<":"<<e.second<<" ";
          for(auto& e:other) std::cerr<<"other "<<e.first<<":"<<e.second<<" ";
          std::cerr<<"\n";
        }
        assert(other==baseline); // Feedback may change own output, never stage timing.
      }
    }
}
int main() {
  curves(); check<ForwardAction>(); check<BackwardAction>(); check<TurnLeftAction>();
  check<TurnRightAction>(); // Side-roll arrival clocks: dedicated mirror and full-power tests.
  check<FrontRollAction>(); check<BackRollAction>(); check<GreetAction>();
  check<PeeAction>(); check<HandstandAction>(); check<FrogJumpAction>();
  std::cout<<"PASS: "<<cases<<" runs / "<<ticks<<" ticks: other 10 actions retain phase/finish timelines across feedback; four speeds, 10/17/45/80ms ticks, millis wrap, cancel/restart and delayed tick\n";
}
