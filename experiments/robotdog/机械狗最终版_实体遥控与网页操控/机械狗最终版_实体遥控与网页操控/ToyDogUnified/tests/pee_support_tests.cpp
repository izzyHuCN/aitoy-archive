// Actual action + pre-change reference. The right rear and every stage time
// must match; three support legs must correct to fixed initial references.
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include "../src/actions/PeeAction.h"
#include "pee_reference.h"
struct Frame {
  std::string phase,before;
  std::array<int,4> command{};
  std::array<int,8> pwm{};
  uint32_t wall=0,t=0;
  bool finished=false;
};
static uint64_t ticks=0; static int runs=0;
template<class Action> static std::vector<Frame> trace(uint32_t dt,char speed,uint32_t base,int scenario,bool wrap) {
  Hardware h; WiFi.mode(WIFI_OFF); testNow=base; h.begin(); h.allowMotion(true);
  const std::array<int,4> initial=wrap?std::array<int,4>{4000,4070,15,3020}:
      std::array<int,4>{BoardConfig::CENTER[0],BoardConfig::CENTER[1],BoardConfig::CENTER[2],BoardConfig::CENTER[3]};
  const std::array<int,4> goal={AdcMath::normalizeADC(initial[0]+200),AdcMath::normalizeADC(initial[1]+80),initial[2],initial[3]};
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,initial[i]);
  Action a(h); if(speed) a.adjustSpeed(speed); assert(a.validate()); a.begin(base);
  uint32_t stageStart=0; std::vector<Frame> frames;
  for(uint32_t t=dt;t<30000 && !a.isFinished();t+=dt) {
    const std::string before=a.phase(); const uint32_t wall=t-stageStart;
    for(int i=0;i<4;++i) {
      int reading=(before=="LUNGE" && t<100)?initial[i]:goal[i];
      if(before!="LUNGE") {
        if(scenario==1 || scenario==5) reading=goal[i]+120;
        if(scenario==2) reading=goal[i]-120;
        if(scenario==3) reading=goal[i]+int(t%7)-3;
        if(scenario==4 && i==1) reading=goal[i]+120;
        if(before=="LB-SHAKE" && i==2 && (scenario==0 || scenario==4))
          reading=goal[i]+((wall/50)&1U?-25:25); // Already at current timed target.
      }
      h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(reading));
      if(scenario==5 && i<3 && before!="LUNGE" && t<2000) {
        h.data.adcCandidateAcceptedThisTick[i]=false;
        h.data.adcRecoveryPending[i]=true;
      }
    }
    testNow=base+t; a.update(testNow,dt); assert(!a.isFault());
    Frame f; f.phase=a.phase(); f.before=before; f.t=t; f.finished=a.isFinished();
    if(f.phase!=before) stageStart=t;
    f.wall=t-stageStart;
    for(int i=0;i<4;++i) {
      f.command[i]=h.data.adcCommand[i]; assert(std::abs(f.command[i])<=255);
      for(int j=0;j<2;++j) f.pwm[2*i+j]=testPWM[BoardConfig::M[i][j]];
    }
    frames.push_back(f); ++ticks;
    if(t==dt*30) a.printParameters();
    Console.flushBudget();
  }
  assert(a.isFinished()); a.cancel();
  for(int i=0;i<4;++i) assert(h.data.adcCommand[i]==0);
  a.begin(testNow); a.cancel(); ++runs; return frames;
}
static void restart() {
  Hardware h; h.begin(); h.allowMotion(true); testNow=0;
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,BoardConfig::CENTER[i]);
  PeeAction a(h); a.begin(0);
  // First action's LB initial reference is BoardConfig::CENTER[2].
  h.filter.acceptFilteredADC(2,BoardConfig::CENTER[2]+120);
  for(int t=10;t<=400;t+=10) { testNow=t; a.update(t,10); }
  assert(h.data.adcCommand[2]<0);
  a.cancel();
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,BoardConfig::CENTER[i]+200);
  testNow=500; a.begin(500);
  for(int t=510;t<=900;t+=10) {
    for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,BoardConfig::CENTER[i]+200);
    testNow=t; a.update(t,10); assert(h.data.adcCommand[2]==0);
  }
  a.cancel();
}
int main() {
  restart(); bool sawReturn[3]={false,false,false},sawShake=false;
  for(uint32_t dt:{10U,17U,45U,80U}) for(char speed:{char(0),'1','2','3'})
    for(uint32_t base:{0U,0xfffff000U}) for(int scenario:{0,1,2,3,4,5}) for(bool wrap:{false,true}) {
      const auto old=trace<PeeReference>(dt,speed,base,scenario,wrap);
      const auto actual=trace<PeeAction>(dt,speed,base,scenario,wrap);
      assert(old.size()==actual.size());
      for(size_t n=0;n<actual.size();++n) {
        const auto& f=actual[n]; const auto& r=old[n];
        assert(f.phase==r.phase && f.finished==r.finished && f.wall==r.wall);
        assert(f.command[3]==r.command[3] && f.pwm[6]==r.pwm[6] && f.pwm[7]==r.pwm[7]);
        if(f.finished) { for(int c:f.command) assert(c==0); continue; }
        for(int i=0;i<3;++i) {
          if(f.phase=="LUNGE") continue;
          const bool shake=i==2 && f.phase=="LB-SHAKE";
          assert(std::abs(f.command[i])<=(shake?255:200));
          if(scenario==5 && f.before!="LUNGE" && f.t<2000) assert(f.command[i]==0);
          if(f.before!=f.phase) continue;
          if(shake) {
            sawShake=true;
            if(f.wall%50>=40) assert(f.command[i]==0); // Original brake tails.
            if(scenario==0 || scenario==4) assert(f.command[i]==0); // At target brakes immediately.
            if(scenario==3) assert(f.command[i]*(((f.wall/50)&1U)?-1:1)>=0);
          } else if(scenario==0 || scenario==3 || (scenario==4 && i!=1)) assert(f.command[i]==0);
          if(scenario==1 || (scenario==5 && f.t>=2000) || (scenario==4 && i==1)) {
            assert(f.command[i]<=0); sawReturn[i]|=f.command[i]<0;
          }
          if(scenario==2) assert(f.command[i]>=0);
        }
      }
    }
  assert(sawReturn[0] && sawReturn[1] && sawReturn[2] && sawShake);
  std::cout<<"PASS: "<<runs<<" Pee paired runs / "<<ticks
           <<" ticks: exact original RB PWM and all phase times, three fixed support references with bidirectional PWM return, LB shake about initial center/arrival brake/tails, ADC wrap/dropout/recovery, independent legs and restart\n";
}
