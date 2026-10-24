#include <cassert>
#include <iostream>
#include <string>
#include "../src/actions/FrogJumpAction.h"
#include "reference/frog_reference_first_two.h"

int main() {
  int cases=0; uint64_t frames=0;
  for(uint32_t dt:{10U,17U,45U,80U}) for(char preset:{char(0),'1','2','3'})
    for(uint32_t base:{0U,0xfffffc18U}) for(bool noisy:{false,true}) {
      Hardware h,reference; WiFi.mode(WIFI_OFF); h.begin(); reference.begin();
      h.allowMotion(true); reference.allowMotion(true);
      FrogJumpAction a(h); FrogReferenceFirstTwo old(reference);
      if(preset) { a.adjustSpeed(preset); old.adjustSpeed(preset); }
      assert(a.validate() && old.validate()); testNow=base; a.begin(base); old.begin(base);
      bool wind=false,pause=false,flip=false;
      for(uint32_t t=0;t<=5000;t+=dt) {
        if(t) {
          for(int i=0;i<4;++i) {
            const int measured=noisy?int((t*97U+i*331U)%4096):BoardConfig::CENTER[i];
            h.filter.acceptFilteredADC(i,measured); reference.filter.acceptFilteredADC(i,measured);
          }
          testNow=base+t; a.update(testNow,dt); old.update(testNow,dt);
        }
        assert(std::string(a.phase())==old.phase() && a.isFinished()==old.isFinished());
        assert(!a.isFault());
        for(int i=0;i<4;++i) {
          assert(h.data.adcCommand[i]==reference.data.adcCommand[i]);
          assert(h.data.electricalPWM[i]==reference.data.electricalPWM[i]);
        }
        const std::string phase=a.phase();
        if(phase=="WINDUP") { wind=true; assert(h.data.adcCommand[0]==0 && h.data.adcCommand[1]==0); }
        if(phase=="WINDUP-PAUSE") { pause=true; for(int i=0;i<4;++i) assert(h.data.adcCommand[i]==0); }
        if(phase=="FLIP") flip=true;
        if(t==dt*3) { a.printParameters(); old.printParameters(); }
        Console.flushBudget(); ++frames;
        if(a.isFinished()) break;
      }
      assert(a.isFinished() && wind && pause && flip);
      a.cancel(); for(int i=0;i<4;++i) assert(h.data.adcCommand[i]==0);
      a.begin(testNow); assert(std::string(a.phase())=="WINDUP"); a.cancel(); ++cases;
    }
  std::cout<<"PASS: "<<cases<<" frog/reference comparisons / "<<frames
           <<" frames: exact stage 1/100ms pause/stage 2 PWM, electrical polarity and clocks from attached file; no third stage; speed/tick/noise/wrap/print/restart\n";
}
