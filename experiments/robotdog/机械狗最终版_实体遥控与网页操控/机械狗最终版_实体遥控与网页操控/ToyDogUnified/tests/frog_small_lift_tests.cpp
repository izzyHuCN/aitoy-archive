#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include "../src/actions/FrogJumpAction.h"
#include "reference/frog_before_right_tuning.h"
#include "current_frog_parameters.h"

static int runs=0;
static void scripted(uint32_t dt,char preset,uint32_t base,bool wrap,bool dropout) {
  Hardware h,reference; WiFi.mode(WIFI_OFF); h.begin(); reference.begin();
  h.allowMotion(true); reference.allowMotion(true); testNow=base;
  const int initial[4]={wrap?4070:1881,wrap?25:2793,2510,3020};
  const int head[2]={1,-1};
  for(int i=0;i<4;++i) { h.filter.acceptFilteredADC(i,initial[i]); reference.filter.acceptFilteredADC(i,initial[i]); }
  FrogJumpAction a(h); FrogBeforeRightTuning old(reference);
  if(preset) { a.adjustSpeed(preset); old.adjustSpeed(preset); }
  assert(a.validate()); a.begin(base); old.begin(base);
  uint32_t stageStart=0; bool lift=false,lower=false,land=false;
  for(uint32_t t=dt;t<5000 && !a.isFinished();t+=dt) {
    const std::string before=a.phase(); const uint32_t wall=t-stageStart;
    for(int i=0;i<4;++i) {
      int measured=initial[i];
      if(i<2 && before=="FLIP") measured=AdcMath::normalizeADC(initial[i]+head[i]*(wall<100?0:CURRENT_FROG_LIFT_ADC));
      if(i<2 && before=="LAND") measured=AdcMath::normalizeADC(initial[i]+head[i]*(wall<100?CURRENT_FROG_LIFT_ADC:0));
      h.filter.acceptFilteredADC(i,measured); reference.filter.acceptFilteredADC(i,measured);
      if(dropout && i<2 && wall%100<40) h.data.adcCandidateAcceptedThisTick[i]=false;
    }
    testNow=base+t; a.update(testNow,dt); old.update(testNow,dt);
    const std::string phase=a.phase(); if(phase!=before) stageStart=t;
    assert(!a.isFault());
    for(int i=2;i<4;++i) assert(h.data.adcCommand[i]==reference.data.adcCommand[i]);
    for(int i=0;i<2;++i) {
      const int u=h.data.adcCommand[i]; assert(std::abs(u)<=CURRENT_FROG_FRONT_MAX_PWM);
      if(!h.data.adcCandidateAcceptedThisTick[i]) { assert(u==0); continue; }
      if(before!=phase) continue;
      if(phase=="WINDUP" || phase=="WINDUP-PAUSE") assert(u==0);
      if(phase=="FLIP") {
        if(wall>=100) assert(u==0);
        else { assert(u*head[i]>=0); lift|=u!=0; }
      }
      if(phase=="LAND") {
        land=true;
        if(wall>=100) assert(u==0);
        else { assert(u*head[i]<=0); lower|=u!=0; }
      }
    }
    a.printParameters(); Console.flushBudget();
  }
  assert(a.isFinished() && lift && lower && land);
  a.cancel(); for(int i=0;i<4;++i) assert(h.data.adcCommand[i]==0);
  // New begin must replace the old support pose.
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,initial[i]+40);
  a.begin(testNow); assert(std::string(a.phase())=="WINDUP"); a.cancel(); ++runs;
}
static void plant(uint32_t dt,char preset,uint32_t base,bool wrap) {
  Hardware h; WiFi.mode(WIFI_OFF); h.begin(); h.allowMotion(true); testNow=base;
  const int initial[4]={wrap?4070:1881,wrap?25:2793,2510,3020}; const int head[2]={1,-1};
  float position[2]={},velocity[2]={},peak[2]={};
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,initial[i]);
  Hardware oldHardware; oldHardware.begin(); oldHardware.allowMotion(true);
  for(int i=0;i<4;++i) oldHardware.filter.acceptFilteredADC(i,initial[i]);
  FrogBeforeRightTuning old(oldHardware); old.adjustSpeed(preset); old.begin(base);
  FrogJumpAction a(h); a.adjustSpeed(preset); a.begin(base);
  for(uint32_t t=dt;t<5000 && !a.isFinished();t+=dt) {
    for(int i=0;i<2;++i) {
      const float desired=float(h.data.adcCommand[i])*4500.0f/255;
      velocity[i]+=(desired-velocity[i])*float(dt)/(20+float(dt));
      position[i]+=velocity[i]*float(dt)/1000;
      peak[i]=std::max(peak[i],position[i]*head[i]);
      h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(initial[i]+int(lroundf(position[i]))));
      oldHardware.filter.acceptFilteredADC(i,h.data.adc[i]);
    }
    testNow=base+t; a.update(testNow,dt); old.update(testNow,dt);
    assert(!a.isFault() && std::string(a.phase())==old.phase());
    for(int i=0;i<4;++i) assert(h.data.adcCommand[i]==oldHardware.data.adcCommand[i]);
    Console.flushBudget();
  }
  assert(a.isFinished());
  for(int i=0;i<2;++i) { assert(peak[i]>0 && peak[i]<CURRENT_FROG_LIFT_ADC+200); }
  ++runs;
}
int main() {
  for(uint32_t dt:{10U,17U,45U}) for(char speed:{'1','2','3'}) for(uint32_t base:{0U,0xfffffc18U})
    for(bool wrap:{false,true}) for(bool dropout:{false,true}) scripted(dt,speed,base,wrap,dropout);
  for(uint32_t dt:{5U,10U,17U}) for(char speed:{'1','2','3'}) for(uint32_t base:{0U,0xfffffc18U})
    for(bool wrap:{false,true}) plant(dt,speed,base,wrap);
  std::cout<<"PASS: "<<runs<<" frog snapshot runs: current local ADC/PWM/rate settings and paired model outputs preserved; stage lift/hold/return, ADC wrap/dropout, restart, speed and motor models\n";
}
