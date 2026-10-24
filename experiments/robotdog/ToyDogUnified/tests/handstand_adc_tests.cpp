// Real action versus pre-change reference: rear motors, return and timing
// remain exact; front travel is measured independently in each stage.
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include "../src/actions/HandstandAction.h"
#include "handstand_reference.h"
struct Frame {
  std::string phase,before;
  std::array<int,4> command{};
  std::array<int,8> pwm{};
  std::array<bool,2> reached{},fresh{};
  std::array<int,2> progress{},distance{};
  uint32_t wall=0;
  bool finished=false;
};
static uint64_t ticks=0; static int runs=0;
static int measuredProgress(int scenario,int i,uint32_t elapsed,int distance,bool kneel) {
  if(scenario==0) return elapsed>=(kneel?80U:(i==0?400U:800U))?distance:0;
  if(scenario==1) return i==0 && elapsed>=(kneel?80U:400U)?distance:0;
  if(scenario==2) {
    if(elapsed>=(kneel?160U:700U)) return distance/2; // Forced rebound after arrival.
    return elapsed>=(kneel?80U:400U)?distance+60:0;
  }
  if(scenario==3) return distance+100; // Rejected until recovery; never drive stale.
  if(scenario==4) return -int(elapsed/10); // Wrong-way external motion must not reverse the motor.
  if(scenario==5) return !kneel && elapsed>=1400?distance:(elapsed>=80?distance-100:0);
  const int deadband=kneel?40:10;
  return distance-deadband-(elapsed>=120?0:1); // Boundary + per-leg calibration test.
}
template<class Action> static std::vector<Frame> trace(uint32_t dt,char speed,uint32_t base,int scenario,bool wrap,bool calibrated=false) {
  Hardware h; WiFi.mode(WIFI_OFF); testNow=base; h.begin(); h.allowMotion(true);
  const int initial[4]={wrap?100:BoardConfig::CENTER[0],wrap?4000:BoardConfig::CENTER[1],BoardConfig::CENTER[2],BoardConfig::CENTER[3]};
  const int kneelSpan[2]={calibrated?840:800,calibrated?760:800};
  const int riseSpan[2]={calibrated?920:888,calibrated?856:888};
  const int kneelDir[2]={-1,1},riseDir[2]={1,-1};
  int kneePosition[2]={initial[0],initial[1]},riseEntry[2]={};
  bool kneeReached[2]={},riseReached[2]={};
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,initial[i]);
  Action a(h); if(speed) a.adjustSpeed(speed); assert(a.validate()); a.begin(base);
  std::vector<Frame> result; uint32_t stageStart=0;
  for(uint32_t t=dt;t<40000 && !a.isFinished();t+=dt) {
    const std::string before=a.phase(); const uint32_t elapsed=t-stageStart;
    std::array<int,4> reading={initial[0],initial[1],initial[2],initial[3]};
    std::array<bool,2> fresh={true,true};
    std::array<int,2> progress={};
    for(int i=0;i<2;++i) {
      if(before=="POUNCE") {
        progress[i]=measuredProgress(scenario,i,elapsed,kneelSpan[i],true);
        reading[i]=AdcMath::normalizeADC(initial[i]+kneelDir[i]*progress[i]);
        kneePosition[i]=reading[i];
        fresh[i]=!(scenario==3 && t>=20);
        if(fresh[i] && progress[i]>=kneelSpan[i]-40) kneeReached[i]=true;
      } else if(before=="RISE") {
        progress[i]=measuredProgress(scenario,i,elapsed,riseSpan[i],false);
        reading[i]=AdcMath::normalizeADC(riseEntry[i]+riseDir[i]*progress[i]);
        fresh[i]=!(scenario==3 && elapsed<400);
        if(fresh[i] && progress[i]>=riseSpan[i]-10) riseReached[i]=true;
      } else {
        // The pause can move the real leg: RISE must start from this actual
        // position, not CENTER or an assumed successful 800-count kneel.
        reading[i]=AdcMath::normalizeADC(kneePosition[i]+(scenario==1?37:0));
      }
    }
    for(int i=0;i<4;++i) {
      h.filter.acceptFilteredADC(i,reading[i]);
      h.data.adcLargeJumpRejectedThisTick[i]=false; // sampleAll clears this each tick.
      if(i<2 && !fresh[i]) {
        h.data.adcCandidateAcceptedThisTick[i]=false;
        h.data.adcLargeJumpRejectedThisTick[i]=true;
      }
    }
    testNow=base+t; a.update(testNow,dt); assert(!a.isFault());
    Frame f; f.phase=a.phase(); f.before=before; f.fresh=fresh; f.progress=progress;
    if(f.phase!=before) {
      stageStart=t;
      if(f.phase=="RISE") for(int i=0;i<2;++i) riseEntry[i]=reading[i];
    }
    f.wall=t-stageStart; f.finished=a.isFinished();
    for(int i=0;i<4;++i) {
      f.command[i]=h.data.adcCommand[i]; assert(std::abs(f.command[i])<=255);
      for(int j=0;j<2;++j) f.pwm[2*i+j]=testPWM[BoardConfig::M[i][j]];
      if(i<2) {
        f.reached[i]=f.phase=="POUNCE"?kneeReached[i]:riseReached[i];
        f.distance[i]=f.phase=="POUNCE"?kneelSpan[i]:riseSpan[i];
      }
    }
    result.push_back(f); ++ticks;
    if(t==dt*20) a.printParameters();
    Console.flushBudget();
  }
  assert(a.isFinished()); a.cancel();
  for(int i=0;i<4;++i) assert(h.data.adcCommand[i]==0);
  for(int i=0;i<4;++i) {
    h.filter.acceptFilteredADC(i,initial[i]); h.data.adcLargeJumpRejectedThisTick[i]=false;
  }
  a.begin(testNow); assert(h.data.adcCommand[0]<0 && h.data.adcCommand[1]>0);
  a.cancel(); ++runs; return result;
}
static bool sawNear=false,sawIndependent=false,sawBeyondOldPulse=false,sawReboundBrake=false;
static void verify(const std::vector<Frame>& actual,const std::vector<Frame>& reference,int scenario) {
  assert(actual.size()==reference.size());
  for(size_t n=0;n<actual.size();++n) {
    const auto& f=actual[n]; const auto& old=reference[n];
    assert(f.phase==old.phase && f.finished==old.finished && f.wall==old.wall);
    for(int i=2;i<4;++i) {
      assert(f.command[i]==old.command[i]);
      assert(f.pwm[2*i]==old.pwm[2*i] && f.pwm[2*i+1]==old.pwm[2*i+1]);
    }
    const bool kneel=f.phase=="POUNCE",rise=f.phase=="RISE";
    if(!kneel && !rise) {
      for(int i=0;i<2;++i) assert(f.command[i]==old.command[i]);
      continue;
    }
    const int direction[2]={kneel?-1:1,kneel?1:-1};
    for(int i=0;i<2;++i) {
      assert(f.command[i]*direction[i]>=0); // Arrival never causes a corrective reversal.
      if(f.reached[i] || !f.fresh[i]) assert(f.command[i]==0);
      else if(f.before==f.phase) assert(f.command[i]*direction[i]>0);
      if(scenario==5 && f.before==f.phase && f.progress[i]==f.distance[i]-100) {
        assert(std::abs(f.command[i])<=(kneel?140:100)); sawNear=true;
      }
      if(scenario==2 && f.reached[i] && f.progress[i]==f.distance[i]/2) sawReboundBrake=true;
      if(scenario==1 && rise && f.command[i]!=0 && old.command[i]==0) sawBeyondOldPulse=true;
    }
    if(rise && f.reached[0] && !f.reached[1] && f.command[1]!=0) sawIndependent=true;
  }
}
int main() {
  Hardware h; h.begin();
  assert(!HandstandInvalidKneel(h).validate()); assert(!HandstandInvalidRise(h).validate());
  for(uint32_t dt:{10U,17U,45U,80U}) for(char speed:{char(0),'1','2','3'})
    for(uint32_t base:{0U,0xfffff000U}) for(int scenario=0;scenario<7;++scenario) for(bool wrap:{false,true}) {
      verify(trace<HandstandAction>(dt,speed,base,scenario,wrap),
             trace<HandstandReference>(dt,speed,base,scenario,wrap),scenario);
    }
  for(uint32_t dt:{10U,17U,45U,80U}) for(uint32_t base:{0U,0xfffff000U}) for(bool wrap:{false,true})
    verify(trace<HandstandCalibrated>(dt,0,base,6,wrap,true),
           trace<HandstandReference>(dt,0,base,6,wrap,true),6);
  assert(sawNear && sawIndependent && sawBeyondOldPulse && sawReboundBrake);
  std::cout<<"PASS: "<<runs<<" Handstand paired runs / "<<ticks
           <<" ticks: ADC kneel 800/rise 888 from real entries, independent arrival/overshoot/rebound brakes, near-target slowdown, fixed direction, wrap/stale samples, per-leg calibration bounds, exact rear/return/timeline and restart\n";
}
