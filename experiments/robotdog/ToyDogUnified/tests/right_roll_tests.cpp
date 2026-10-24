// Compare real left/right controllers with mirrored physical ADC feedback.
// Physical I/O is stubbed; goals, controller, output polarity and timing are real.
#include <cassert>
#include <iostream>
#include <string>
#include "../src/actions/RollLeftAction.h"
#include "../src/actions/RollRightAction.h"

static void setup(Hardware& h) {
  h.begin(); h.allowMotion(true);
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,BoardConfig::CENTER[i]);
}
static void equalOutputs(Hardware& l, Hardware& r, RollLeftAction& a, RollRightAction& b) {
  assert(std::string(a.phase())==b.phase());
  assert(a.isFinished()==b.isFinished());
  assert(a.isFault()==b.isFault());
  assert(a.isTestHold()==b.isTestHold());
  for(int i=0;i<4;++i) {
    const int j=i^1;
    if(r.data.adcCommand[j]!=-l.data.adcCommand[i]) {
      std::cerr << "Mirror mismatch t=" << testNow << " phase=" << a.phase()
                << " leg=" << i << " leftPos=" << l.data.adc[i]
                << " rightPos=" << r.data.adc[j] << " leftCommand=" << l.data.adcCommand[i]
                << " rightCommand=" << r.data.adcCommand[j] << '\n';
    }
    assert(r.data.adcCommand[j]==-l.data.adcCommand[i]);
    assert(r.data.electricalPWM[j]==-l.data.electricalPWM[i]);
  }
}
int main() {
  WiFi.mode(WIFI_OFF);
  uint64_t ticks=0;
  int runs=0;
  for(int scenario=0;scenario<4;++scenario)
    for(uint32_t dt:{10U,17U,45U})
      for(char preset:{char(0),'1','2','3'})
        for(uint32_t base:{0U,0xfffffc18U}) {
          Hardware left,right; setup(left); setup(right);
          RollLeftAction a(left); RollRightAction b(right);
          assert(a.type()==ActionType::RollLeft && b.type()==ActionType::RollRight);
          assert(std::string(a.name())=="左翻滚" && std::string(b.name())=="右翻滚");
          if(preset) { a.adjustSpeed(preset); b.adjustSpeed(preset); }
          assert(a.validate() && b.validate());
          long offsets[4]={}; uint32_t random=92541U;
          testNow=base; a.begin(testNow); b.begin(testNow);
          equalOutputs(left,right,a,b);
          for(int tick=1;tick<=1200;++tick) {
            testNow=base+uint32_t(tick)*dt;
            for(int i=0;i<4;++i) {
              if(scenario==1) offsets[i]+=left.data.electricalPWM[i]/14;
              if(scenario==2) {
                random=random*1664525U+1013904223U;
                offsets[i]+=int((random>>16)%401)-200;
              }
              if(scenario==3) offsets[i]+=(tick%40<20?90:-90)*(i%2?-1:1);
              const int j=i^1;
              left.filter.acceptFilteredADC(i,AdcMath::normalizeADC(int(BoardConfig::CENTER[i]+offsets[i])));
              right.filter.acceptFilteredADC(j,AdcMath::normalizeADC(int(BoardConfig::CENTER[j]-offsets[i])));
            }
            if(tick==100) { a.adjustSpeed('+'); b.adjustSpeed('+'); }
            if(tick==200) { a.adjustSpeed('3'); b.adjustSpeed('3'); }
            a.update(testNow,dt); b.update(testNow,dt);
            equalOutputs(left,right,a,b);
            assert(!a.isFault() && !b.isFault()); // Ordinary motion timeout stops for reset, not device fault.
            if(tick==750) { a.cancel(); b.cancel(); equalOutputs(left,right,a,b); }
            if(tick==800) {
              // ActionManager completes actual-position reset before restarting an action.
              for(int i=0;i<4;++i) {
                offsets[i]=0;
                left.filter.acceptFilteredADC(i,BoardConfig::CENTER[i]);
                right.filter.acceptFilteredADC(i,BoardConfig::CENTER[i]);
              }
              a.begin(testNow); b.begin(testNow); equalOutputs(left,right,a,b);
            }
            Console.flushBudget(); ++ticks;
          }
          a.cancel(); b.cancel(); equalOutputs(left,right,a,b); ++runs;
        }
  std::cout << "PASS: " << runs << " paired mirrored controllers / " << ticks
            << " ticks: every leg ADC command/electrical PWM, phase, timing, blocked continuation, speed, cancel/restart and wrap match left-roll mirror\n";
}
