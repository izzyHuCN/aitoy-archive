// Compare real left/right state machines with mirrored qualified feedback; no hardware access.
#include <cassert>
#include <iostream>
#include <string>
#include <vector>
#include <utility>
#include <type_traits>
#include "../src/actions/RollLeftAction.h"
#include "../src/actions/RollRightAction.h"

using Timeline = std::vector<std::pair<std::string,uint32_t>>;
template<class Action>
Timeline timeline(int scenario, uint32_t dt, char preset, uint32_t base) {
  constexpr bool right=std::is_same<Action,RollRightAction>::value;
  const long leftGoals[5][4]={{2031,1683,1430,3060},{881,1683,1430,3850},
    {881,578,910,3850},{1881,578,910,3850},{1881,1928,910,3050}};
  const long rightGoals[5][4]={{2961,2613,2500,4130},{2961,3763,1710,4130},
    {4066,3763,1710,4650},{4066,2763,1710,4650},{2716,2763,2510,4650}};
  Hardware h; WiFi.mode(WIFI_OFF); h.begin(); h.allowMotion(true);
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,BoardConfig::CENTER[i]);
  Action a(h); if(preset) a.adjustSpeed(preset);
  testNow=base; a.begin(base);
  Timeline result{{a.phase(),0}};
  uint32_t entered=0;
  for(uint32_t elapsed=dt;elapsed<=10000 && !a.isFinished();elapsed+=dt) {
    std::string phase=a.phase(); int row=-1;
    if(phase=="TIP") row=0; else if(phase=="INERTIA") row=1;
    else if(phase=="PUSH-A") row=2; else if(phase=="PUSH-B") row=3;
    else if(phase=="PUSH-C") row=4;
    uint32_t arrival=(scenario==2 && row==1)?50:140;
    if(scenario!=0 && row>=0 && elapsed-entered>=arrival) {
      const long* goals=right?rightGoals[row]:leftGoals[row];
      for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(int(goals[i])));
    }
    testNow=base+elapsed; a.update(testNow,dt); assert(!a.isFault());
    if(phase!=a.phase()) {
      result.emplace_back(a.phase(),elapsed); entered=elapsed;
    }
    Console.flushBudget();
  }
  assert(a.isFinished() && result.size()==6);
  return result;
}
int main() {
  int cases=0;
  for(int scenario=0;scenario<3;++scenario)
    for(uint32_t dt:{10U,17U,45U})
      for(char preset:{char(0),'1','2','3'})
        for(uint32_t base:{0U,0xfffffc18U}) {
          Timeline left=timeline<RollLeftAction>(scenario,dt,preset,base);
          Timeline right=timeline<RollRightAction>(scenario,dt,preset,base);
          if(left!=right) {
            for(size_t i=0;i<left.size();++i)
              std::cerr<<left[i].first<<" left="<<left[i].second<<" right="<<right[i].second<<"\n";
            assert(left==right);
          }
          ++cases;
        }
  const Timeline blocked=timeline<RollRightAction>(0,10,0,0);
  const uint32_t expected[]={0,1000,1600,3680,5180,6180};
  for(size_t i=0;i<blocked.size();++i) assert(blocked[i].second==expected[i]);
  const Timeline late=timeline<RollRightAction>(1,10,0,0);
  assert(late[2].second-late[1].second==600);
  const Timeline early=timeline<RollRightAction>(2,10,0,0);
  assert(early==late); // 前两段定时；PUSH-A可因到顶/回拉结束提前切换。
  assert(late[3].second<blocked[3].second);
  std::cout<<"PASS: "<<cases<<" paired timelines match left-roll (blocked/late/early arrival, "
              "10/17/45ms ticks, default/three speeds, millis wrap); PUSH-A arrival-driven with bounded timeouts\n";
}
