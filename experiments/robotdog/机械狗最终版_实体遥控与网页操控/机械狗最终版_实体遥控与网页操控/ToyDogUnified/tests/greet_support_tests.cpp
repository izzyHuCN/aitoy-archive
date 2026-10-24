// ADC-defined RISE travel and persistent target on the actual greeting action.
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include "../src/actions/GreetAction.h"
static bool controlled(const std::string& s) {
  return s=="RISE" || s=="RISE-SETTLE" || s=="WAVE-PREP" || s=="WAVE" || s=="WAVE-RETURN" || s=="PAUSE2";
}
static void brake(const Hardware& h,int i) {
  assert(h.data.electricalPWM[i]==0);
  assert(testPWM[BoardConfig::M[i][0]]==255 && testPWM[BoardConfig::M[i][1]]==255);
}
static void controller() {
  RearPositionHold::Config c; c.innerADC=4; c.outerADC=12;
  for(uint32_t base:{0U,0xffffff00U}) for(int start:{20,1800,4075}) for(int sign:{-1,1}) {
    RearPositionHold h; uint32_t now=base;
    const int target=AdcMath::normalizeADC(start+sign*64);
    h.setTarget(target,now);
    assert(h.captured && h.targetADC==target);
    assert(h.command(start,true,now,c)==0 && h.targetADC==target);
    int u=0;
    for(int n=0;n<50;++n) {
      now+=10; u=h.command(start,true,now,c);
      assert(u*sign>=0 && std::abs(u)<=200 && h.targetADC==target);
    }
    assert(u*sign>0); // A blocked leg keeps correcting to the preset target.
    now+=10; assert(h.command(target,true,now,c)==0); // First ADC-arrival tick brakes.
    now+=10; assert(h.command(start,false,now,c)==0 && h.targetADC==target);
    for(int n=0;n<80;++n) { now+=10; h.command(target,true,now,c); }
    for(int n=0;n<100;++n) {
      now+=10;
      assert(h.command(AdcMath::normalizeADC(target+n%7-3),true,now,c)==0);
    }
    // Overshoot must return to the original target, never adopt the new ADC.
    for(int n=0;n<50;++n) {
      now+=10; u=h.command(AdcMath::normalizeADC(target+sign*80),true,now,c);
      assert(u*sign<=0 && std::abs(u)<=200 && h.targetADC==target);
    }
    assert(u*sign<0);
    h.reset(); assert(!h.captured);
  }
}
int main() {
  controller(); uint64_t ticks=0; int runs=0;
  for(uint32_t dt:{10U,17U,45U,80U}) for(char speed:{char(0),'1','2','3'})
    for(uint32_t base:{0U,0xfffff000U}) for(bool disturbed:{false,true}) {
      Hardware h; WiFi.mode(WIFI_OFF); testNow=base; h.begin(); h.allowMotion(true);
      const int start[4]={1881,2793,3000,2500};
      const int target[4]={1881,2793,2400,3100}; // Preserve user's -600 / +600 ADC travel.
      for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,start[i]);
      GreetAction a(h); if(speed) a.adjustSpeed(speed); assert(a.validate()); a.begin(base);
      bool sawRise=false,sawWave=false,sawSweep=false,sawLeftRise=false,sawRightRise=false;
      bool sawLeftReturn=false,sawRightReturn=false; uint32_t riseStart=0,waveStart=0;
      for(uint32_t t=dt;t<30000 && !a.isFinished();t+=dt) {
        const std::string before=a.phase(); testNow=base+t;
        if(before=="RISE" && !sawRise) { sawRise=true; riseStart=t; }
        if(before=="WAVE" && !sawWave) { sawWave=true; waveStart=t; }
        for(int i=0;i<4;++i) {
          int reading=start[i];
          if(controlled(before) && before!="RISE") reading=target[i];
          if(before=="RISE" && t-riseStart>=250) reading=target[i];
          if(disturbed && before=="WAVE" && t-waveStart>=100 && t-waveStart<700) {
            if(i==2) reading=target[i]+90;
            if(i==3 && t-waveStart>=400) reading=target[i]-90;
          }
          h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(reading));
        }
        a.update(testNow,dt); assert(!a.isFault()); const std::string phase=a.phase();
        if(controlled(phase)) {
          for(int i=2;i<4;++i) assert(std::abs(h.data.adcCommand[i])<=(phase=="RISE"?220:210));
          if((controlled(before) && before!="RISE") || (before=="RISE" && t-riseStart>=250)) {
            if(!(disturbed && before=="WAVE" && t-waveStart>=100 && t-waveStart<700)) {
              brake(h,2); brake(h,3);
            }
          }
          if(before=="RISE" && t-riseStart<250) {
            if(h.data.adcCommand[2]<0) sawLeftRise=true;
            if(h.data.adcCommand[3]>0) sawRightRise=true;
          }
          if(disturbed && before=="WAVE" && t-waveStart>=250 && t-waveStart<390) {
            if(h.data.adcCommand[2]<0) sawLeftReturn=true;
            brake(h,3); // Right rear already reached target; never waits for left.
          }
          if(disturbed && before=="WAVE" && t-waveStart>=550 && t-waveStart<700)
            if(h.data.adcCommand[3]>0) sawRightReturn=true;
          if(phase=="PAUSE2") { brake(h,2); brake(h,3); }
        }
        if(phase=="SWEEP") {
          sawSweep=true;
          assert(h.data.electricalPWM[2]>=0 && h.data.electricalPWM[3]<=0);
        }
        Console.flushBudget(); ++ticks;
      }
      assert(a.isFinished() && sawRise && sawWave && sawSweep && sawLeftRise && sawRightRise);
      if(disturbed) assert(sawLeftReturn && sawRightReturn);
      for(int i=0;i<4;++i) brake(h,i);
      // Restart uses a new RISE entry; cancel removes correction immediately.
      testNow+=100; a.begin(testNow);
      for(int n=0;n<3000 && std::string(a.phase())!="RISE";++n) {
        testNow+=dt;
        for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,start[i]+100);
        a.update(testNow,dt); Console.flushBudget();
      }
      for(int n=0;n<20;++n) {
        testNow+=dt;
        for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,start[i]+100);
        a.update(testNow,dt);
      }
      assert(h.data.adcCommand[2]<0 && h.data.adcCommand[3]>0);
      h.data.adcCandidateAcceptedThisTick[2]=false;
      testNow+=dt; a.update(testNow,dt); brake(h,2);
      a.cancel(); assert(a.isFinished()); for(int i=0;i<4;++i) brake(h,i);
      a.begin(testNow); assert(h.data.electricalPWM[2]==200 && h.data.electricalPWM[3]==-200);
      a.cancel(); ++runs;
    }
  std::cout<<"PASS: "<<runs<<" ADC RISE/hold runs / "<<ticks
           <<" ticks: user's 600-count travel, lift 200..220 and hold 160..210 preserved; reached target braking, blocked continuation, correction/overshoot, stale ADC braking, cancel/restart and wrap\n";
}
