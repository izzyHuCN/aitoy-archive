// Exercise the actual action: 5 full waves + a headward half-wave. No RF ADC
// dependency or outward finish pulse; original rear hold is tested separately.
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include "../src/actions/GreetAction.h"
static void brake(const Hardware& h,int i) {
  assert(h.data.adcCommand[i]==0);
  assert(testPWM[BoardConfig::M[i][0]]==255 && testPWM[BoardConfig::M[i][1]]==255);
}
static bool finishPhase(const std::string& s) {
  return s=="WAVE-RETURN" || s=="PAUSE2" || s=="SWEEP";
}
int main() {
  uint64_t ticks=0; int runs=0;
  for(uint32_t dt:{10U,17U,45U,80U}) for(int speedCase=0;speedCase<6;++speedCase)
    for(uint32_t base:{0U,0xfffff000U}) for(int scenario:{0,1,2}) {
      Hardware h; WiFi.mode(WIFI_OFF); testNow=base; h.begin(); h.allowMotion(true);
      for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,BoardConfig::CENTER[i]);
      GreetAction a(h); float scale=1;
      if(speedCase>=1 && speedCase<=3) {
        a.adjustSpeed(char('0'+speedCase)); scale=ActionPolicy::SPEED_PRESETS[speedCase-1];
      } else if(speedCase==4 || speedCase==5) {
        const char key=speedCase==4?'-':'+';
        for(int j=0;j<24;++j) a.adjustSpeed(key);
        scale=speedCase==4?ActionPolicy::MIN_SPEED_SCALE:ActionPolicy::MAX_SPEED_SCALE;
      }
      assert(a.validate()); a.begin(base);
      float waveMotion=0; int halves=0,lastSign=0;
      bool sawWave=false,sawFinish=false,sawSweep=false;
      for(uint32_t t=dt;t<40000 && !a.isFinished();t+=dt) {
        const std::string before=a.phase();
        if(before=="WAVE") waveMotion+=float(dt)*scale;
        for(int i=0;i<4;++i) {
          h.filter.acceptFilteredADC(i,scenario==1?int((t*97U+i*971U)%4096):BoardConfig::CENTER[i]);
          if(scenario==2) { // Entire greeting with no fresh RF ADC samples.
            h.data.adcCandidateAcceptedThisTick[1]=false;
            h.data.adcRecoveryPending[1]=true;
          }
        }
        testNow=base+t; a.update(testNow,dt);
        const std::string phase=a.phase(); assert(!a.isFault());
        if(phase=="WAVE") {
          sawWave=true; assert(waveMotion<4400.01f);
          const int command=h.data.adcCommand[1];
          if(command) {
            const int sign=command>0?1:-1;
            // First half and every odd half are headward (RF HEAD_SIGN=-1).
            const int expectedHalf=int(std::floor(waveMotion/400.0f));
            assert(sign==((expectedHalf&1)?1:-1));
            if(sign!=lastSign) { lastSign=sign; ++halves; }
          }
        }
        if(before=="WAVE" && phase!="WAVE") {
          assert(waveMotion>=4399.99f && waveMotion<4400+float(dt)*scale+0.1f);
          assert(halves==11 && lastSign==-1);
        }
        if(finishPhase(phase)) { sawFinish=true; brake(h,1); }
        if(phase=="SWEEP") sawSweep=true;
        if(t==dt*30) a.printParameters();
        Console.flushBudget(); ++ticks;
      }
      assert(a.isFinished() && sawWave && sawFinish && sawSweep);
      for(int i=0;i<4;++i) brake(h,i);
      a.begin(testNow); a.cancel(); for(int i=0;i<4;++i) brake(h,i);
      ++runs;
    }
  std::cout<<"PASS: "<<runs<<" greeting wave runs / "<<ticks
           <<" ticks: 4400ms motion, 11 alternating half-waves ending headward, RF brake throughout finish, six speeds including min/max, noisy/missing RF ADC, tick/wrap and restart\n";
}
