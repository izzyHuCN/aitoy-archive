// Deterministic traces captured before removing direction learning; mocked hardware only.
#include <iostream>
#include <iomanip>
#include "../src/actions/ForwardAction.h"
#include "../src/actions/BackwardAction.h"
#include "../src/actions/TurnLeftAction.h"
#include "../src/actions/TurnRightAction.h"
#include "../src/actions/RollLeftAction.h"
#include "../src/actions/RollRightAction.h"
#include "../src/actions/FrontRollAction.h"
#include "../src/actions/BackRollAction.h"
#include "../src/actions/GreetAction.h"
#include "../src/actions/PeeAction.h"
#include "../src/actions/HandstandAction.h"
#include "../src/actions/FrogJumpAction.h"

struct TraceHash {
  uint64_t hash = 14695981039346656037ULL;
  void byte(uint8_t value) { hash = (hash ^ value) * 1099511628211ULL; }
  void number(uint32_t value) { for (int j=0;j<4;++j) byte(uint8_t(value >> (8*j))); }
  void text(const char* value) { while (*value) byte(uint8_t(*value++)); byte(0); }
};
template <class Action> void trace(const char* name) {
  for (int scenario=0;scenario<3;++scenario) {
    Hardware hw;
    hw.begin();
    hw.allowMotion(true);
    hw.data.state = ST_ACTION;
    for(int i=0;i<4;++i) hw.data.adc[i]=hw.data.adcBatchCandidate[i]=BoardConfig::CENTER[i];
    Action action(hw);
    if(!action.validate()) std::abort();
    testNow=0;
    action.begin(testNow);
    TraceHash hash;
    uint32_t random=12345;
    for(int tick=0;tick<3000;++tick) {
      uint32_t dt = scenario==0 ? 10 : scenario==1 ? 17 : 45;
      testNow += dt;
      for(int i=0;i<4;++i) {
        int position=BoardConfig::CENTER[i];
        if(scenario==1) {
          // Simple motor-response fixture, fixed and identical before/after the change.
          position=hw.data.adc[i]+(hw.data.electricalPWM[i]/16);
        } else if(scenario==2) {
          random = random * 1664525U + 1013904223U;
          position=int((random>>16)&4095U);
        }
        hw.data.adc[i]=hw.data.adcBatchCandidate[i]=AdcMath::normalizeADC(position);
      }
      if(tick==100) action.adjustSpeed('1');
      if(tick==200) action.adjustSpeed('+');
      if(tick==300) action.adjustSpeed('3');
      action.update(testNow,dt);
      hash.number(testNow);
      hash.number(action.isFinished());
      hash.number(action.isFault());
      hash.text(action.phase());
      hash.number(hw.data.state);
      for(int i=0;i<4;++i) {
        hash.number(uint32_t(hw.data.electricalPWM[i]));
        hash.number(uint32_t(hw.data.adcCommand[i]));
      }
      Console.flushBudget();
    }
    action.cancel();
    hash.number(action.isFinished());
    for(int i=0;i<4;++i) hash.number(uint32_t(hw.data.electricalPWM[i]));
    std::cout << name << '/' << scenario << ' ' << std::hex << std::setw(16)
              << std::setfill('0') << hash.hash << std::dec << '\n';
  }
}
int main() {
  WiFi.mode(WIFI_OFF);
  trace<ForwardAction>("Forward");
  trace<BackwardAction>("Backward");
  trace<TurnLeftAction>("TurnLeft");
  trace<TurnRightAction>("TurnRight");
  trace<RollLeftAction>("RollLeft");
  trace<RollRightAction>("RollRight");
  trace<FrontRollAction>("FrontRoll");
  trace<BackRollAction>("BackRoll");
  trace<GreetAction>("Greet");
  trace<PeeAction>("Pee");
  trace<HandstandAction>("Handstand");
  trace<FrogJumpAction>("FrogJump");
}
