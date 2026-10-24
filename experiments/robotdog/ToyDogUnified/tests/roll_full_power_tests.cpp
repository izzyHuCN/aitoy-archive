// Production controllers with accepted/rejected ADC, including wrap and overshoot.
#include <cassert>
#include <iostream>
#include <string>
#include <type_traits>
#include "../src/actions/RollLeftAction.h"
#include "../src/actions/RollRightAction.h"

template<class Action> void check(char speed,uint32_t base) {
  constexpr bool right=std::is_same_v<Action,RollRightAction>;
  const int front=right?0:1, rear=right?3:2, direction=right?1:-1;
  const int start=right?4000:50;
  Hardware h; WiFi.mode(WIFI_OFF); h.begin(); h.allowMotion(true);
  auto sample=[&](int i,int offset) {
    h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(start+direction*offset));
  };
  for(int i=0;i<4;++i) sample(i,0);
  Action a(h); a.adjustSpeed(speed); assert(a.validate());
  auto tick=[&](uint32_t t,uint32_t dt) { testNow=base+t; a.update(testNow,dt); assert(!a.isFault()); };
  auto command=[&](int i) { return h.data.adcCommand[i]; };
  testNow=base; a.begin(base); tick(1000,1000); tick(1600,600);
  assert(std::string(a.phase())=="PUSH-A");
  assert(command(front)==direction*255 && command(rear)==0);
  tick(1679,79); assert(command(rear)==0);
  tick(1680,1); assert(command(rear)==direction*255);

  // Rejecting either sample brakes only that leg and cannot declare a peak.
  sample(rear,560); h.data.adcLargeJumpRejectedThisTick[rear]=true;
  tick(1690,10); assert(command(rear)==0 && command(front)==direction*255);
  h.data.adcLargeJumpRejectedThisTick[rear]=false;
  tick(1700,10); assert(command(rear)==-direction*255 && command(front)==direction*255);
  sample(front,1205); tick(1710,10);
  assert(command(front)==-direction*255 && command(rear)==-direction*255);
  assert(h.data.goalADC[front]==AdcMath::normalizeADC(start+direction*(1105-1350)));
  assert(h.data.goalADC[rear]==AdcMath::normalizeADC(start+direction*(520-1350)));
  a.printParameters(); a.adjustSpeed('-'); tick(1720,10);
  assert(command(front)==-direction*255 && command(rear)==-direction*255);

  // Return is anchored to the planned peak even after a 100/40-count overshoot.
  sample(rear,520-1350); tick(1730,10);
  assert(command(rear)==0 && command(front)==-direction*255);
  sample(front,1105-1350); tick(1740,10);
  assert(std::string(a.phase())=="PUSH-B" && command(front)==0 && command(rear)==0);
  tick(3240,1500); assert(std::string(a.phase())=="PUSH-C");
  assert(command(front)==0 && command(rear)==0); // No second kick-leg return.
  tick(3310,70);
  for(int i=0;i<4;++i) if(command(i)) assert(std::abs(command(i))==255);
  tick(4240,930); assert(a.isFinished());

  // Cancel and restart capture this run's entry; old targets cannot leak.
  a.cancel(); for(int i=0;i<4;++i) assert(command(i)==0);
  for(int i=0;i<4;++i) sample(i,300);
  testNow=base+5000; a.begin(testNow); tick(6000,1000); tick(6600,600);
  assert(command(front)==direction*255);
  assert(h.data.goalADC[front]==AdcMath::normalizeADC(start+direction*(300+1105)));
  a.cancel(); for(int i=0;i<4;++i) assert(command(i)==0);

  // With no motion, each leg brakes at its own deadline without blind reversal.
  for(int i=0;i<4;++i) sample(i,0);
  testNow=base+7000; a.begin(testNow); tick(8000,1000); tick(8600,600);
  tick(8680,80); tick(10600,1920);
  assert(command(front)==0 && command(rear)==direction*255);
  tick(10680,80); assert(std::string(a.phase())=="PUSH-B");
  assert(command(front)==0 && command(rear)==0);
  a.cancel();

  // A return that stalls is also bounded, independently for the two legs.
  testNow=base+12000; a.begin(testNow); tick(13000,1000); tick(13600,600);
  sample(front,1105); tick(13610,10);
  sample(rear,520); tick(13680,70);
  assert(command(front)==-direction*255 && command(rear)==-direction*255);
  tick(14610,930); assert(command(front)==0 && command(rear)==-direction*255);
  tick(14680,70); assert(std::string(a.phase())=="PUSH-B"); a.cancel();
}
int main() {
  for(char speed:{'1','2','3'}) for(uint32_t base:{0U,0xfffffc18U}) {
    check<RollLeftAction>(speed,base); check<RollRightAction>(speed,base);
  }
  std::cout<<"PASS: 12 left/right speed/wrap cases: full 255, independent immediate reversal, both return targets, overshoot, ADC rejection, no double return, cancel/restart, kick/return timeouts\n";
}
