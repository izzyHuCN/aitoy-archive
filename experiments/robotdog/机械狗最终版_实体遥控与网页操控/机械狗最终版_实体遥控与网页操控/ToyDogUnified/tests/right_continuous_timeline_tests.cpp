#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include "../src/actions/RollRightAction.h"
#include "right_timeline_invalid.h"

static int runs=0, frames=0;
static int pulse(double t,int duration,int minimum,int maximum,int ramp,int direction) {
  if(t<0 || t>=duration) return 0;
  const double gain=std::min(1.0,std::min(t/ramp,(duration-t)/ramp));
  return direction*int(std::lround(minimum+(maximum-minimum)*gain));
}
// Independent absolute-time specification, not the action's stage machinery.
static const char* phaseAt(double t) {
  if(t<285) return "TIP";
  if(t<485) return "INERTIA";
  if(t<1031) return "PUSH-A";
  if(t<1254) return "PUSH-B";
  if(t<1432) return "PUSH-C";
  return "DONE";
}
static int expected(double t,int i) {
  if(t<285) {
    if(i==0 || i==3) return pulse(t,285,200,230,10,+1);
    if(i==1) return pulse(t,40,200,230,10,-1);
    return 0;
  }
  if(t<485) {
    if(i==1) return pulse(t-285,200,200,255,15,+1);
    if(i==2) return pulse(t-285,197,200,255,15,-1);
    return 0;
  }
  if(t<1031) {
    if(i==0) return t<731?255:-255;
    if(i==3) return t<574?255:t<930?-255:0;
    return 0;
  }
  if(t<1254) return i==1?-255:0;
  if(t<1432) return i==2?255:0;
  return 0;
}
struct Rig {
  Hardware h; uint32_t base;
  explicit Rig(uint32_t start):base(start) {
    testNow=base; WiFi.mode(WIFI_OFF); assert(h.begin()); h.allowMotion(true);
    for(int i=0;i<4;++i) h.data.goalADC[i]=123+i;
  }
  void feedback(int mode,uint32_t frame) {
    for(int i=0;i<4;++i) {
      h.data.adc[i]=mode==1?AdcMath::normalizeADC(int(frame)*37+i*900):4000;
      h.data.adcFilterReady[i]=mode!=5;
      h.data.adcCandidateAcceptedThisTick[i]=mode!=2 && mode!=5;
      h.data.adcLargeJumpRejectedThisTick[i]=mode==3;
      h.data.adcRecoveryPending[i]=mode==4;
    }
  }
  void check(RollRightAction& a,double motion,bool exact=false) {
    assert(!a.isFault() && !a.isTestHold());
    const double tolerance=exact?0:0.001;
    const std::string phase=a.phase();
    assert((a.isFinished() && phase=="CANCELLED") || phase==phaseAt(motion) ||
           phase==phaseAt(motion-tolerance) || phase==phaseAt(motion+tolerance));
    int active=0;
    for(int i=0;i<4;++i) {
      const int command=h.data.adcCommand[i];
      assert(std::abs(command-expected(motion,i))<=1 ||
             std::abs(command-expected(motion-tolerance,i))<=1 ||
             std::abs(command-expected(motion+tolerance,i))<=1);
      assert(h.data.goalADC[i]==123+i); // No ADC target capture or feedback correction.
      if(command) {
        ++active;
        const int electric=command*BoardConfig::HOME_ADC_RESPONSE_SIGN[i]*BoardConfig::SGN[i]*BoardConfig::motorDir[i];
        assert(h.data.electricalPWM[i]==electric);
        assert(testPWM[BoardConfig::M[i][electric>0?0:1]]==std::abs(electric));
        assert(testPWM[BoardConfig::M[i][electric>0?1:0]]==0);
      } else {
        assert(h.data.electricalPWM[i]==0);
        assert(testPWM[BoardConfig::M[i][0]]==255 && testPWM[BoardConfig::M[i][1]]==255);
      }
    }
    if(!a.isFinished()) assert(active>0); // No all-leg idle gap anywhere in the action.
    ++frames;
  }
  void tick(RollRightAction& a,uint32_t offset,uint32_t suppliedDt) {
    testNow=base+offset; a.update(testNow,suppliedDt);
  }
};
static void sweep(uint32_t base,char preset,uint32_t interval,int mode) {
  Rig r(base); RollRightAction a(r.h); a.adjustSpeed(preset); assert(a.validate());
  const float speed=preset=='1'?0.7f:preset=='3'?1.3f:1.0f;
  r.feedback(mode,0); a.begin(base); r.check(a,0,true);
  for(uint32_t offset=interval; offset<5000; offset+=interval) {
    r.feedback(mode,offset);
    // Deliberately clipped/zero caller dt: scheduling must follow now, not dt.
    r.tick(a,offset,offset%3==0?0:std::min(interval,10U));
    r.check(a,double(offset)*speed);
    if(offset%173==0) { a.printParameters(); r.check(a,double(offset)*speed); }
    if(a.isFinished()) break;
  }
  assert(a.isFinished()); a.cancel(); r.check(a,1432,true);
  r.feedback(mode,0); a.adjustSpeed('2'); a.begin(base+6000); r.base+=6000; r.check(a,0,true);
  r.tick(a,574,1); r.check(a,574,true); assert(r.h.data.adcCommand[3]==-255);
  a.cancel(); ++runs;
}
static void boundaries(uint32_t base) {
  Rig r(base); RollRightAction a(r.h); r.feedback(5,0); a.begin(base);
  for(uint32_t t:{39U,40U,284U,285U,484U,485U,573U,574U,730U,731U,929U,930U,1030U,1031U,1253U,1254U,1431U,1432U}) {
    r.tick(a,t,0); r.check(a,t,true);
  }
  // Long tick crosses several boundaries; immediately output only the current window.
  a.begin(base); r.tick(a,630,10); r.check(a,630,true);
  assert(r.h.data.adcCommand[0]==255 && r.h.data.adcCommand[3]==-255);
  r.tick(a,1255,10); r.check(a,1255,true);
  r.tick(a,10000,10); r.check(a,10000,true);
  a.begin(base); r.tick(a,550,10); a.cancel(); r.check(a,1432,true);
  r.tick(a,560,10); r.check(a,1432,true);
  a.begin(base); r.check(a,0,true);
  r.tick(a,400,10); r.check(a,400,true); a.adjustSpeed('3');
  r.tick(a,500,10); r.check(a,400+100*double(1.3f));
  r.tick(a,540,10); r.check(a,400+140*double(1.3f));
  assert(r.h.data.adcCommand[3]==-255); a.cancel(); ++runs;
}
int main() {
  Hardware h; h.begin();
  assert(!RightBadReturnDirection(h).validate());
  assert(!RightBadPWM(h).validate()); assert(!RightBadReturnTime(h).validate());
  for(uint32_t base:{0U,0xfffffc18U}) {
    boundaries(base);
    for(char preset:{'1','2','3'}) for(uint32_t interval:{1U,10U,17U,80U})
      for(int mode=0;mode<6;++mode) sweep(base,preset,interval,mode);
  }
  std::cout<<"PASS: "<<runs<<" right continuous timeline runs / "<<frames
           <<" frames: fixed deadlines, immediate reverse RB/LF, no ADC gates/holds/delays/all-leg idle, "
             "stationary/wrapping/stale/rejected/recovery/never-ready feedback, physical PWM polarity, "
             "speed/live change, clipped dt, multi-stage overshoot, millis wrap, print/cancel/restart and invalid settings\n";
}
