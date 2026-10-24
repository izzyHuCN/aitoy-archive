#include <cassert>
#include <iostream>
#include <string>
#include <vector>
#include "../src/actions/ExerciseAction.h"
#include "../src/app/ActionManager.h"
#include "../src/services/ResetService.h"
#include "../src/actions/FrontRollAction.h"
#include "../src/actions/RollRightAction.h"
#include "../src/actions/BackRollAction.h"
#include "../src/actions/RollLeftAction.h"
#include "../src/actions/HandstandAction.h"
#include "../src/actions/BackwardAction.h"
#include "../src/actions/ForwardAction.h"

struct ExerciseProbe {
  static long travel(const ExercisePrepAction& a) { return a.spinTravel; }
  static ExercisePrepAction& prep(ExerciseAction& a) { return a.prep; }
  static uint32_t since(const ExerciseAction& a) { return a.stepSince; }
  static int index(const ExerciseAction& a) { return a.index; }
  static int repeat(const ExerciseAction& a) { return a.repeat; }
  static bool resetting(const ExerciseAction& a) { return a.resetting; }
};
struct FakeReset : IResetControl {
  int requests=0,aborts=0;
  bool done=false,fault=false,refuse=false;
  bool requestReset(ResetOptions,uint32_t) override { ++requests; done=false; return !refuse; }
  void update(uint32_t) override { done=true; }
  bool isDone() const override { return done; }
  bool isFault() const override { return fault; }
  void abort() override { ++aborts; done=false; }
  const char* phase() override { return "RESET"; }
};
struct FakeOta : IOtaControl {
  bool off=true,upload=false;
  int opens=0;
  bool isOff() const override { return off; }
  bool isUploading() const override { return upload; }
  void close(const char*) override { off=true; }
  void open(uint32_t,bool) override { ++opens; off=false; }
  bool takeExpired() override { return false; }
};
struct FakeAction : IAction {
  ActionType kind;
  int starts=0,cancels=0,updates=0;
  bool done=true,fault=false;
  explicit FakeAction(ActionType t):kind(t) {}
  const char* name() const override { return "TEST"; }
  ActionType type() const override { return kind; }
  uint8_t version() const override { return 1; }
  void begin(uint32_t) override { ++starts; done=false; }
  void update(uint32_t,uint32_t) override { ++updates; done=true; }
  bool isFinished() const override { return done; }
  bool isFault() const override { return fault; }
  void cancel() override { ++cancels; done=true; }
  void printParameters() override {}
  bool validate() override { return true; }
};
static void initialize(Hardware& h) {
  WiFi.mode(WIFI_OFF); assert(h.begin()); h.allowMotion(true);
  for(int i=0;i<4;++i) { testAnalog[i]=BoardConfig::CENTER[i]; h.filter.acceptFilteredADC(i,testAnalog[i]); }
}
static void brakeCheck(const Hardware& h) {
  for(int i=0;i<4;++i) {
    assert(h.data.electricalPWM[i]==0);
    assert(testPWM[BoardConfig::M[i][0]]==255 && testPWM[BoardConfig::M[i][1]]==255);
  }
}
// Complete the real ADC warmup through wrapped samples and fixed rear targets.
static void warmupFrame(ExercisePrepAction& a,Hardware& h,uint32_t dt=10) {
  testNow+=dt;
  const std::string before=a.phase();
  for(int i=0;i<4;++i) {
    int value=h.data.adc[i];
    if(before=="ARM_1080" && i==1) value=AdcMath::normalizeADC(value-100);
    else if(before!="ARM_1080") value=h.data.goalADC[i];
    h.filter.acceptFilteredADC(i,value);
  }
  a.update(testNow,dt);
}
static void prepTests(uint32_t base,char speed) {
  Hardware h; initialize(h); ExercisePrepAction a(h); assert(a.validate());
  testNow=base; a.adjustSpeed(speed); a.begin(testNow);
  a.update(testNow,0); // Capture the actual first sample.
  for(int n=0;n<40;++n) { warmupFrame(a,h); assert(std::string(a.phase())=="ARM_1080"); }
  assert(ExerciseProbe::travel(a)==4000); // One circle does not complete 1080 degrees.
  const long prior=ExerciseProbe::travel(a);
  h.data.adcCandidateAcceptedThisTick[1]=false; testNow+=10; a.update(testNow,10);
  assert(h.data.electricalPWM[1]==0 && ExerciseProbe::travel(a)==prior);
  h.filter.acceptFilteredADC(1,h.data.adc[1]);
  std::vector<uint32_t> crossings;
  bool lastPositive=false,hasWave=false;
  int minimum=9999,maximum=-9999;
  int frames=0;
  while(!a.isFinished() && frames++<4000) {
    warmupFrame(a,h);
    if(std::string(a.phase())=="ARM_1080") assert(h.data.adcCommand[1]<0);
    if(std::string(a.phase())=="FRONT_WAVE") {
      const int left=AdcMath::circularSignedDelta(h.data.goalADC[0],BoardConfig::CENTER[0]);
      const int right=-AdcMath::circularSignedDelta(h.data.goalADC[1],BoardConfig::CENTER[1]);
      if(left && right) {
        assert(std::abs(left+right-1150)<=1);
        minimum=std::min(minimum,left); maximum=std::max(maximum,left);
        const bool positive=left>575;
        if(hasWave && positive && !lastPositive) crossings.push_back(testNow);
        hasWave=true; lastPositive=positive;
      }
    }
  }
  assert(a.isFinished() && !a.isFault());
  assert(ExerciseProbe::travel(a)>=3*4096-20 && ExerciseProbe::travel(a)<3*4096+100);
  assert(minimum<=55 && maximum>=1095 && crossings.size()>4);
  assert(uint32_t(crossings[1]-crossings[0])>uint32_t(crossings.back()-crossings[crossings.size()-2]));
  brakeCheck(h);
  a.cancel(); a.begin(testNow); assert(ExerciseProbe::travel(a)==0 && !a.isFinished());
  a.update(testNow,0);
  // Jitter and wrong-direction displacement cannot manufacture rotations.
  for(int n=0;n<100;++n) {
    h.filter.acceptFilteredADC(1,AdcMath::normalizeADC(BoardConfig::CENTER[1]+(n%2?10:0)));
    testNow+=10; a.update(testNow,10);
  }
  assert(ExerciseProbe::travel(a)<20 && std::string(a.phase())=="ARM_1080");
  h.data.adcCandidateAcceptedThisTick[1]=false; testNow+=300; a.update(testNow,300);
  h.filter.acceptFilteredADC(1,h.data.adc[1]); testNow+=10; a.update(testNow,10);
  assert(a.isFault() && a.isFinished());
  a.cancel(); a.begin(testNow); a.update(testNow,0); testNow+=15000; a.update(testNow,15000);
  assert(a.isFault());
}
static void sequenceTests(uint32_t base) {
  Hardware h; initialize(h); FakeReset reset;
  FakeAction front(ActionType::FrontRoll),right(ActionType::RollRight),back(ActionType::BackRoll),
    left(ActionType::RollLeft),hand(ActionType::Handstand),backward(ActionType::Backward),forward(ActionType::Forward);
  ExerciseAction a(h,reset,front,right,back,left,hand,backward,forward); assert(a.validate());
  testNow=base; a.begin(testNow);
  auto& prep=ExerciseProbe::prep(a);
  while(!prep.isFinished()) warmupFrame(prep,h);
  std::vector<std::string> stages;
  uint32_t backDuration=0,forwardDuration=0;
  for(int n=0;n<2000 && !a.isFinished();++n) {
    const std::string before=a.phase(); const uint32_t since=ExerciseProbe::since(a);
    testNow+=10; a.update(testNow,10);
    if(before!=a.phase() && before!="EXERCISE_RESET") stages.push_back(before);
    if(before=="BACKWARD_3S" && before!=a.phase()) backDuration=uint32_t(testNow-since);
    if(before=="FORWARD_3S" && before!=a.phase()) forwardDuration=uint32_t(testNow-since);
  }
  assert(a.isFinished() && !a.isFault() && reset.requests==13);
  assert(front.starts==3 && right.starts==2 && back.starts==3 && left.starts==2 && hand.starts==1);
  assert(backDuration==3000 && forwardDuration==3000);
  assert(backward.starts>1 && forward.starts>1 && backward.cancels==1 && forward.cancels==1);
  assert((stages==std::vector<std::string>{"WARMUP","FRONT_X2","FRONT_X2","RIGHT_X2","RIGHT_X2",
    "BACK_X2","BACK_X2","LEFT_X2","LEFT_X2","HANDSTAND_WAVE","BACKWARD_3S","FORWARD_3S","FRONT_X1","BACK_X1"}));
  // Cancel during an internal reset invalidates it and next begin restarts the full sequence.
  a.begin(testNow); prep.cancel(); testNow+=10; a.update(testNow,10); assert(ExerciseProbe::resetting(a));
  a.cancel(); assert(reset.aborts==1); brakeCheck(h);
  a.begin(testNow); assert(ExerciseProbe::index(a)==0 && ExerciseProbe::repeat(a)==0);
  // Reset refusal and a child fault end the whole combination.
  reset.refuse=true; prep.cancel(); testNow+=10; a.update(testNow,10); assert(a.isFault());
  reset.refuse=false; a.begin(testNow); prep.cancel(); testNow+=10; a.update(testNow,10);
  testNow+=10; a.update(testNow,10); front.fault=true; testNow+=10; a.update(testNow,10);
  assert(a.isFault() && front.cancels>0);
}
static void managerTests() {
  Hardware h; initialize(h); FakeReset reset; FakeOta ota; FaultManager faults;
  FakeAction front(ActionType::FrontRoll),right(ActionType::RollRight),back(ActionType::BackRoll),
    left(ActionType::RollLeft),hand(ActionType::Handstand),backward(ActionType::Backward),forward(ActionType::Forward);
  ExerciseAction a(h,reset,front,right,back,left,hand,backward,forward);
  ActionManager manager(h,reset,ota,faults); assert(manager.registerAction(a));
  InputEvent e; assert(decodeButton('t',e.button) && e.button==ButtonId::DANCE);
  assert(decodeButton(0x8d,e.button) && e.button==ButtonId::DANCE);
  testNow=0; manager.boot(testNow,true); manager.update(++testNow,1);
  e.button=ButtonId::DANCE; manager.handle(e); manager.update(++testNow,1); manager.update(++testNow,1);
  assert(manager.activeAction()==&a && manager.getState()==ManagerState::Running);
  manager.handle(e); assert(manager.queuedCount()==1);
  e.button=ButtonId::STOP; manager.handle(e); assert(a.isFinished() && manager.queuedCount()==0); brakeCheck(h);
  manager.update(++testNow,1); manager.update(++testNow,1);
  e.button=ButtonId::DANCE; manager.handle(e); manager.update(++testNow,1); manager.update(++testNow,1);
  ota.upload=true; e.button=ButtonId::RELEASE; manager.handle(e); assert(!a.isFinished());
  ota.upload=false; manager.handle(e); assert(a.isFinished() && manager.getState()==ManagerState::Released);
}
static void realSequence(uint32_t base) {
  Hardware h; initialize(h); ResetService reset(h);
  FrontRollAction front(h); RollRightAction right(h); BackRollAction back(h); RollLeftAction left(h);
  HandstandAction hand(h); BackwardAction backward(h); ForwardAction forward(h);
  ExerciseAction a(h,reset,front,right,back,left,hand,backward,forward); assert(a.validate());
  float position[4],velocity[4]{};
  for(int i=0;i<4;++i) position[i]=float(BoardConfig::CENTER[i]);
  testNow=base; a.begin(testNow);
  int starts[10]{}; starts[0]=1; bool wasReset=false;
  uint32_t elapsed=0;
  for(elapsed=10;elapsed<=180000 && !a.isFinished();elapsed+=10) {
    for(int i=0;i<4;++i) {
      const int pwm=h.data.electricalPWM[i];
      const float effort=std::max(0.0f,float(std::abs(pwm))-40.0f)*(pwm<0?-1:1);
      velocity[i]+=(effort*30.0f-velocity[i])*10.0f/50.0f;
      position[i]+=velocity[i]*0.01f;
      testAnalog[i]=AdcMath::normalizeADC(int(std::lround(position[i])));
    }
    const std::string before=ExerciseProbe::prep(a).phase();
    testNow=base+elapsed; h.filter.sampleAll(); a.update(testNow,10);
    if(a.isFault()) std::cerr<<"Prep prior phase="<<before<<" ADC="<<h.data.adc[2]<<","<<h.data.adc[3]<<" goals="<<h.data.goalADC[2]<<","<<h.data.goalADC[3]<<"\n";
    const bool nowReset=ExerciseProbe::resetting(a);
    if(wasReset && !nowReset && !a.isFinished()) ++starts[ExerciseProbe::index(a)];
    wasReset=nowReset;
    Console.flushBudget();
  }
  if(a.isFault() || !a.isFinished()) std::cerr<<"Real sequence stopped: "<<a.phase()<<" elapsed="<<elapsed<<" index="<<ExerciseProbe::index(a)<<"\n";
  assert(a.isFinished() && !a.isFault());
  const int expected[10]={1,2,2,2,2,1,1,1,1,1};
  for(int i=0;i<10;++i) assert(starts[i]==expected[i]);
  brakeCheck(h);
}
int main() {
  for(uint32_t base : {0U,0xfffff800U}) for(char speed : {'1','2','3'}) prepTests(base,speed);
  sequenceTests(0); sequenceTests(0xfffff800U); managerTests(); realSequence(0); realSequence(0xfffff800U);
  std::cout<<"PASS: exercise three actual turns, ADC seam/jitter/dropout/deadline, alternating accelerating front wave, all 14 segments/counts, 3-second gait continuation, wraparound, cancel/restart/faults, t/binary mapping, queue/STOP/RELEASE/OTA isolation\n";
}
