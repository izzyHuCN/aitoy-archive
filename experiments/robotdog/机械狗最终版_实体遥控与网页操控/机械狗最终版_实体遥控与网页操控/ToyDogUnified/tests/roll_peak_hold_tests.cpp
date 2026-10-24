#include <cassert>
#include <iostream>
#include <string>
#include <type_traits>
#include "../src/actions/RollLeftAction.h"
#include "../src/actions/RollRightAction.h"
#include "current_left_roll_parameters.h"

static std::string actionLog;
static size_t captureLog(const uint8_t* bytes,size_t count) {
  actionLog.append(reinterpret_cast<const char*>(bytes),count);
  return count;
}
static void drainLog() {
  for(;;) {
    const int room=Console.availableForWrite();
    Console.flushBudget();
    if(Console.availableForWrite()==room) break;
  }
}

template<class Action> void check(char preset,uint32_t base) {
  constexpr bool right=std::is_same_v<Action,RollRightAction>;
  const int rearSpan=CURRENT_LEFT_ROLL_REAR_ADC;
  const int front=right?0:1,rear=right?3:2,direction=right?1:-1,start=right?4000:50;
  Hardware h; WiFi.mode(WIFI_OFF); h.begin(); h.allowMotion(true);
  auto sample=[&](int i,int offset) { h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(start+direction*offset)); };
  auto resetSamples=[&]() { for(int i=0;i<4;++i) sample(i,0); };
  resetSamples(); Action a(h); a.adjustSpeed(preset); assert(a.validate());
  const uint32_t rearExtra=right ? CURRENT_RIGHT_REAR_DELAY-CURRENT_LEFT_REAR_DELAY : 0;
  auto tick=[&](uint32_t t,uint32_t /*dt*/) {
    // Rear-arrival scenarios follow this side's delay; front timeout and hold stay wall-clock based.
    const bool delayedArrival=(t==1680 || t==1750 || t==1800 || t==25680 ||
        (t>=31700 && t<40000) || (t>=41700 && t<50000) ||
        (t>=51700 && t<60000) || (t>=71700 && t<80000));
    const uint32_t previous=testNow;
    testNow=base+t+(delayedArrival?rearExtra:0);
    a.update(testNow,uint32_t(testNow-previous));
  };
  auto command=[&](int i) { return h.data.adcCommand[i]; };
  auto brakeLatched=[&](int i) {
    assert(command(i)==0 && h.data.electricalPWM[i]==0);
    assert(testPWM[BoardConfig::M[i][0]]==255 && testPWM[BoardConfig::M[i][1]]==255);
  };
  testNow=base; a.begin(base); tick(1000,1000); tick(1600,600);
  assert(std::string(a.phase())=="PUSH-A" && command(front)==direction*255 && command(rear)==0);
  tick(1680,80); assert(command(rear)==direction*255);
  sample(rear,520); tick(1750,70); assert(command(rear)==direction*255);
  sample(rear,rearSpan); tick(1800,50); assert(command(rear)==0 && command(front)==direction*255);
  // The first leg latches immediately, even if its ADC later retreats while the other kicks.
  sample(rear,420); tick(2000,200); brakeLatched(rear);
  tick(3650,1650); assert(!a.isFault() && std::string(a.phase())=="PUSH-A" && command(front)==direction*255);
  brakeLatched(rear);
  // Arrival at 3 seconds is valid; both latch flags start a fixed 600ms brake hold.
  sample(front,1105); tick(4600,950); assert(command(front)==0 && command(rear)==0);
  sample(front,1005); tick(4700,100); brakeLatched(front); brakeLatched(rear);
  sample(front,1105); tick(4800,100); assert(command(front)==0);
  h.data.adcLargeJumpRejectedThisTick[rear]=true; tick(4890,90); assert(command(rear)==0);
  h.data.adcLargeJumpRejectedThisTick[rear]=false; tick(4900,10);
  sample(front,1205); sample(rear,rearSpan+80); tick(5199,299);
  brakeLatched(front); brakeLatched(rear); assert(std::string(a.phase())=="PUSH-A");
  tick(5200,1); assert(command(front)==-direction*255 && command(rear)==-direction*255);
  assert(h.data.goalADC[front]==AdcMath::normalizeADC(start+direction*(1105-1350)));
  assert(h.data.goalADC[rear]==AdcMath::normalizeADC(start+direction*(rearSpan-1350)));
  sample(rear,rearSpan-1350); tick(5220,20); assert(command(rear)==0 && command(front)==-direction*255);
  sample(front,1105-1350); tick(5230,10); assert(std::string(a.phase())=="PUSH-B" && !a.isFault());
  tick(6730,1500); assert(std::string(a.phase())=="PUSH-C"); tick(7730,1000); assert(a.isFinished() && !a.isFault());
  a.cancel(); for(int i=0;i<4;++i) assert(command(i)==0);
  // Blocked legs cannot timeout into PUSH-B. First leg's deadline is exactly four seconds.
  resetSamples(); testNow=base+10000; a.begin(testNow); tick(11000,1000); tick(11600,600);
  tick(15599,3999); assert(!a.isFault() && command(front)==direction*255);
  drainLog(); actionLog.clear();
  tick(15600,1); assert(!a.isFault() && a.isFinished()); for(int i=0;i<4;++i) brakeLatched(i);
  drainLog(); assert(actionLog.empty());
  // The delayed rear retains its own four-second allowance, then ends the roll for reset.
  resetSamples(); testNow=base+20000; a.begin(testNow); tick(21000,1000); tick(21600,600);
  sample(front,1105); tick(21700,100); tick(25600,3900); assert(!a.isFault());
  drainLog(); actionLog.clear();
  tick(25680,80); assert(!a.isFault() && a.isFinished()); for(int i=0;i<4;++i) brakeLatched(i);
  drainLog(); assert(actionLog.empty());
  // Return remains full power but is bounded; an unfinished return cannot enter PUSH-B.
  resetSamples(); testNow=base+30000; a.begin(testNow); tick(31000,1000); tick(31600,600);
  sample(front,1105); sample(rear,rearSpan); tick(31700,100); tick(32300,600);
  assert(command(front)==-direction*255 && command(rear)==-direction*255);
  tick(33300,1000); assert(!a.isFault() && !a.isFinished() && command(front)==-direction*255);
  tick(34299,999); assert(!a.isFinished() && command(rear)==-direction*255);
  drainLog(); actionLog.clear();
  tick(34300,1); assert(!a.isFault() && a.isFinished()); for(int i=0;i<4;++i) brakeLatched(i);
  drainLog(); assert(actionLog.empty());
  // ADC loss or overshoot cannot re-drive a latched peak or extend the 600ms wall timer.
  resetSamples(); testNow=base+40000; a.begin(testNow); tick(41000,1000); tick(41600,600);
  sample(front,1105); sample(rear,rearSpan); tick(41700,100);
  sample(front,1205); tick(41800,100); brakeLatched(front); brakeLatched(rear);
  h.data.adcCandidateAcceptedThisTick[front]=false; h.data.adcCandidateAcceptedThisTick[rear]=false;
  tick(42299,499); brakeLatched(front); brakeLatched(rear);
  tick(42300,1); assert(!a.isFault()); brakeLatched(front); brakeLatched(rear);
  h.data.adcCandidateAcceptedThisTick[front]=true; h.data.adcCandidateAcceptedThisTick[rear]=true;
  tick(42400,100); assert(command(front)==-direction*255 && command(rear)==-direction*255);
  sample(front,1105-1350); sample(rear,rearSpan-1350); tick(42410,10);
  assert(std::string(a.phase())=="PUSH-B" && !a.isFault()); a.cancel();
  // Loaded return that needs more than the old 1s now completes; PUSH-B/C durations stay unchanged.
  resetSamples(); testNow=base+50000; a.begin(testNow); tick(51000,1000); tick(51600,600);
  sample(front,1105); sample(rear,rearSpan); tick(51700,100); tick(52300,600);
  sample(front,1105-1000); sample(rear,rearSpan-1000); tick(53300,1000);
  assert(!a.isFinished() && !a.isFault() && command(front)==-direction*255);
  sample(front,1105-1350); sample(rear,rearSpan-1350); tick(53800,500);
  assert(std::string(a.phase())=="PUSH-B" && !a.isFault());
  tick(55300,1500); assert(std::string(a.phase())=="PUSH-C");
  tick(56300,1000); assert(a.isFinished() && !a.isFault());
  // Persistent ADC loss during kick and return remains bounded and ends with hardware brake.
  resetSamples(); testNow=base+60000; a.begin(testNow); tick(61000,1000); tick(61600,600);
  h.data.adcRecoveryPending[front]=true; tick(61610,10); brakeLatched(front);
  drainLog(); actionLog.clear();
  tick(65600,3990); assert(a.isFinished() && !a.isFault()); for(int i=0;i<4;++i) brakeLatched(i);
  drainLog(); assert(actionLog.empty());
  h.data.adcRecoveryPending[front]=false;
  resetSamples(); testNow=base+70000; a.begin(testNow); tick(71000,1000); tick(71600,600);
  sample(front,1105); sample(rear,rearSpan); tick(71700,100); tick(72300,600);
  h.data.adcCandidateAcceptedThisTick[rear]=false; tick(72310,10); brakeLatched(rear);
  sample(front,1105-1350); tick(72320,10); brakeLatched(front);
  drainLog(); actionLog.clear();
  tick(74300,1980); assert(a.isFinished() && !a.isFault()); for(int i=0;i<4;++i) brakeLatched(i);
  drainLog(); assert(actionLog.empty());
  h.data.adcCandidateAcceptedThisTick[rear]=true;
  resetSamples(); a.begin(testNow); assert(!a.isFault() && std::string(a.phase())=="TIP"); a.cancel();
}
int main() {
  Console.setSink(captureLog); drainLog(); actionLog.clear();
  for(char preset:{'1','2','3'}) for(uint32_t base:{0U,0xfffffc18U}) {
    check<RollLeftAction>(preset,base);
    check<RollRightAction>(preset,base);
  }
  Console.setSink(nullptr);
  std::cout<<"PASS: 12 left/right mirrored peak-hold cases: current rear kick ADC keeps driving past old 520 target; 4s kick, 600ms brake latch, 2s return; all kick/return/ADC timeouts silent, braked, normal reset, no device fault; restart\n";
}
