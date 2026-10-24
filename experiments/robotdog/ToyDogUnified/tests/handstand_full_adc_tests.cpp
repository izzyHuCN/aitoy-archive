// Full action feedback, fixed stance references and timed ADC sine goals.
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
  std::array<bool,4> fresh{};
  uint32_t wall=0;
  bool finished=false;
};
static uint64_t ticks=0; static int runs=0;
template<class Action> static std::vector<Frame> trace(uint32_t dt,char speed,uint32_t base,int scenario,bool wrap) {
  Hardware h; WiFi.mode(WIFI_OFF); testNow=base; h.begin(); h.allowMotion(true);
  const int initial[4]={wrap?100:1881,wrap?4000:2793,wrap?4070:2510,wrap?25:3020};
  const int head[2]={1,-1};
  int knee[2],riseStart[2]={},rise[2]={};
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,initial[i]);
  for(int i=0;i<2;++i) knee[i]=AdcMath::normalizeADC(initial[i]-head[i]*800);
  Action a(h); if(speed) a.adjustSpeed(speed); assert(a.validate()); a.begin(base);
  const float scale=speed?ActionPolicy::SPEED_PRESETS[speed-'1']:1;
  uint32_t stageStart=0; std::vector<Frame> frames;
  for(uint32_t t=dt;t<40000 && !a.isFinished();t+=dt) {
    const std::string before=a.phase(); const uint32_t wall=t-stageStart;
    std::array<int,4> reading={initial[0],initial[1],initial[2],initial[3]};
    std::array<bool,4> fresh={true,true,true,true};
    for(int i=0;i<2;++i) {
      if(before=="POUNCE") reading[i]=t>=80?knee[i]:initial[i];
      if(before=="PAUSE") reading[i]=knee[i];
      if(before=="RISE") reading[i]=wall>=200?rise[i]:riseStart[i];
      if(before=="WAVE") reading[i]=rise[i];
      if(before=="RETURN") reading[i]=wall>=200?initial[i]:rise[i];
      if((scenario==1 || scenario==2 || (scenario==3 && i==0)) && before!="POUNCE") {
        const int sign=scenario==2?1:-1;
        if(before=="PAUSE") reading[i]+=sign*head[i]*120;
        if(before=="WAVE" || (before=="RISE" && wall>=600)) reading[i]+=sign*head[i]*120;
        if(before=="RETURN") reading[i]=initial[i]+(scenario==2?-120:120);
      }
    }
    for(int i=2;i<4;++i) {
      if(before=="WAVE") reading[i]=initial[i]+int(lroundf(500*sinf(6.2831853f*float(wall)*scale/900)));
      if(scenario==1) reading[i]=initial[i]+(before=="WAVE"?600:100);
      if(scenario==2) reading[i]=initial[i]-(before=="WAVE"?600:100);
    }
    for(int i=0;i<4;++i) {
      h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(reading[i]));
      h.data.adcLargeJumpRejectedThisTick[i]=false;
      if(scenario==4 && t%500<200) {
        fresh[i]=false; h.data.adcCandidateAcceptedThisTick[i]=false;
        h.data.adcRecoveryPending[i]=true;
      }
    }
    testNow=base+t; a.update(testNow,dt); assert(!a.isFault());
    Frame f; f.phase=a.phase(); f.before=before; f.fresh=fresh; f.finished=a.isFinished();
    if(f.phase!=before) {
      stageStart=t;
      if(f.phase=="RISE") for(int i=0;i<2;++i) {
        riseStart[i]=AdcMath::normalizeADC(reading[i]); rise[i]=AdcMath::normalizeADC(knee[i]+head[i]*HANDSTAND_EXPECTED_RISE_ADC);
      }
    }
    f.wall=t-stageStart;
    for(int i=0;i<4;++i) f.command[i]=h.data.adcCommand[i];
    frames.push_back(f); ++ticks;
    if(t==dt*20) a.printParameters();
    Console.flushBudget();
  }
  assert(a.isFinished()); a.cancel();
  for(int i=0;i<4;++i) assert(h.data.adcCommand[i]==0);
  // Restart establishes a new rear reference, never the previous base ADC.
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(initial[i]+200));
  a.begin(testNow);
  for(int n=0;n<8;++n) {
    testNow+=dt;
    for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(initial[i]+200));
    a.update(testNow,dt); assert(h.data.adcCommand[2]==0 && h.data.adcCommand[3]==0);
  }
  a.cancel(); ++runs; return frames;
}
static int plantRuns=0; static float worstRms=0,largestExcursion=0;
static void plant(uint32_t dt,char speed,uint32_t base,bool wrap) {
  Hardware h; WiFi.mode(WIFI_OFF); testNow=base; h.begin(); h.allowMotion(true);
  const int initial[4]={1881,2793,wrap?4070:2510,wrap?25:3020};
  const int head[2]={1,-1}; int knee[2],rise[2]={};
  float position[2]={},velocity[2]={},low[2]={},high[2]={};
  double squaredError=0; int samples=0; uint32_t stageStart=0;
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,initial[i]);
  for(int i=0;i<2;++i) knee[i]=initial[i]-head[i]*800;
  HandstandAction a(h); a.adjustSpeed(speed); assert(a.validate()); a.begin(base);
  const float scale=ActionPolicy::SPEED_PRESETS[speed-'1'];
  for(uint32_t t=dt;t<40000 && !a.isFinished();t+=dt) {
    const std::string before=a.phase(); const uint32_t wall=t-stageStart;
    for(int j=0;j<2;++j) {
      // Software motor model: calibrated ADC direction, finite response time.
      const float desired=float(h.data.adcCommand[j+2])*4500.0f/255.0f;
      velocity[j]+=(desired-velocity[j])*float(dt)/(20.0f+float(dt));
      position[j]+=velocity[j]*float(dt)/1000.0f;
      h.filter.acceptFilteredADC(j+2,AdcMath::normalizeADC(initial[j+2]+int(lroundf(position[j]))));
      if(before=="WAVE") {
        const float goal=500*sinf(6.2831853f*float(wall)*scale/900);
        squaredError+=(position[j]-goal)*(position[j]-goal); ++samples;
        low[j]=std::min(low[j],position[j]); high[j]=std::max(high[j],position[j]);
      }
    }
    for(int i=0;i<2;++i) {
      int reading=before=="POUNCE" && t<80?initial[i]:knee[i];
      if(before=="RISE" && wall>=200) reading=rise[i];
      if(before=="WAVE") reading=rise[i];
      if(before=="RETURN") reading=initial[i];
      h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(reading));
    }
    testNow=base+t; a.update(testNow,dt); assert(!a.isFault());
    for(int i=2;i<4;++i) assert(std::abs(h.data.adcCommand[i])<=(std::string(a.phase())=="WAVE"?220:255));
    if(std::string(a.phase())!=before) {
      stageStart=t;
      if(std::string(a.phase())=="RISE") for(int i=0;i<2;++i) rise[i]=h.data.adc[i]+head[i]*HANDSTAND_EXPECTED_RISE_ADC;
    }
    Console.flushBudget(); ++ticks;
  }
  assert(a.isFinished() && samples>0);
  const float rms=float(std::sqrt(squaredError/samples)); worstRms=std::max(worstRms,rms);
  assert(rms<250); // Model tracking check, not a physical-machine accuracy claim.
  for(int i=0;i<2;++i) {
    assert(low[i]<-250 && high[i]>250 && low[i]>-505 && high[i]<505);
    largestExcursion=std::max(largestExcursion,std::max(-low[i],high[i]));
  }
  ++plantRuns;
}
int main() {
  Hardware h; h.begin(); assert(!HandstandInvalidKneel(h).validate()); assert(!HandstandInvalidRise(h).validate());
  bool frontSupport[2]={},rearHold[2]={},rearWaveReturn[2]={},returned[4]={};
  for(uint32_t dt:{10U,17U,45U,80U}) for(char speed:{char(0),'1','2','3'})
    for(uint32_t base:{0U,0xfffff000U}) for(int scenario=0;scenario<5;++scenario) for(bool wrap:{false,true}) {
      const auto old=trace<HandstandReference>(dt,speed,base,scenario,wrap);
      const auto actual=trace<HandstandAction>(dt,speed,base,scenario,wrap);
      assert(old.size()==actual.size());
      for(size_t n=0;n<actual.size();++n) {
        const auto& f=actual[n]; assert(f.phase==old[n].phase && f.finished==old[n].finished && f.wall==old[n].wall);
        for(int i=0;i<4;++i) {
          const int u=f.command[i]; assert(std::abs(u)<=255);
          if(f.finished || !f.fresh[i]) { assert(u==0); continue; }
          if(f.before!=f.phase) continue;
          if(scenario==0 && ((i<2 && (f.phase=="PAUSE" || f.phase=="WAVE" || (f.phase=="RISE" && f.wall>=200))) || (i>=2 && f.phase!="WAVE"))) assert(u==0);
          if(i<2 && f.phase=="WAVE" && f.wall>=500 && (scenario==1 || scenario==2 || (scenario==3 && i==0))) {
            const int head=i==0?1:-1;
            assert(u*head*(scenario==2?-1:1)>=0); frontSupport[i]|=u!=0;
          }
          if(scenario==3 && i==1 && f.phase=="WAVE") assert(u==0); // No waiting for sagged LF.
          if(i>=2 && (scenario==1 || scenario==2)) {
            assert(u*(scenario==1?-1:1)>=0);
            if(f.phase=="WAVE") { assert(std::abs(u)<=220); rearWaveReturn[i-2]|=u!=0; }
            else rearHold[i-2]|=u!=0;
          }
          if(f.phase=="RETURN" && f.wall>=500 && (scenario==1 || scenario==2)) {
            assert(u*(scenario==1?-1:1)>=0); returned[i]|=u!=0;
          }
        }
      }
    }
  assert(frontSupport[0] && frontSupport[1] && rearHold[0] && rearHold[1] && rearWaveReturn[0] && rearWaveReturn[1]);
  for(bool seen:returned) assert(seen);
  for(uint32_t dt:{5U,10U,17U}) for(char speed:{'1','2','3'})
    for(uint32_t base:{0U,0xfffff000U}) for(bool wrap:{false,true}) plant(dt,speed,base,wrap);
  std::cout<<"PASS: "<<runs<<" full-HS paired runs, "<<plantRuns<<" rear tracking models / "<<ticks
           <<" ticks: all-stage ADC correction, fixed front support after arrival, rear fixed-center sine/limits/feedforward, initial-position return, exact stage clocks, dropout/restart/wrap; model worst RMS="<<worstRms<<" ADC max excursion="<<largestExcursion<<" ADC\n";
}
