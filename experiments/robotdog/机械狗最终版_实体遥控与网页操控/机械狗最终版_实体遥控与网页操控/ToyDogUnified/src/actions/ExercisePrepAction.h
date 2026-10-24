/** 锻炼开场：右前腿朝头同方向三圈，后腿跪下/撑起，双前腿交替加速摆动。
 * ADC_PERIOD=4096代表一圈；跨零用有符号累计行程，不能用环形最短目标代替三圈。
 * 位置/力度参考GreetAction；使用固定ADC目标，掉采样立即刹车，期限内未到位报故障。
 */
#pragma once
#include "ActionSupport.h"
#include "RearPositionHold.h"
#include "../app/ActionPolicy.h"

class ExercisePrepAction final : public ActionSupport {
 public:
  explicit ExercisePrepAction(Hardware& hardware) : ActionSupport(hardware) {}
  const char* name() const override { return "锻炼开场"; }
  ActionType type() const override { return ActionType::Dance; }
  uint8_t version() const override { return 1; }
  void begin(uint32_t now) override {
    startLifecycle();
    spinPrimed=false; spinTravel=0; spinPrevious=0; lastSpinSample=now;
    motionMs=0; settleActive=false;
    for(int i=0;i<4;++i) {
      base[i]=BoardConfig::CENTER[i];
      hold[i].setTarget(base[i],now);
    }
    stage=Spin; stageSince=now;
    brakeAllHardware();
  }
  void update(uint32_t now,uint32_t dt) override {
    if(finished) return;
    if(stage==Spin) {
      for(int i : {0,2,3}) output(i,positionCommand(i,now,false));
      if(uint32_t(now-stageSince)>=SPIN_MAX_MS) { enterFault("right-arm 1080 travel timeout"); return; }
      if(!fresh(1)) { brakeLeg(1); return; }
      if(!spinPrimed) {
        spinPrimed=true; spinPrevious=adc[1]; lastSpinSample=now;
      } else {
        // Long sensor gaps make full-turn counting ambiguous. Do not assume turns happened.
        if(uint32_t(now-lastSpinSample)>SPIN_SAMPLE_GAP_MS) {
          enterFault("right-arm turn count lost ADC continuity"); return;
        }
        spinTravel+=HEAD_SIGN[1]*circularSignedDelta(adc[1],spinPrevious);
        spinPrevious=adc[1]; lastSpinSample=now;
      }
      const long remaining=SPIN_TRAVEL_ADC-spinTravel;
      if(remaining<=MOVE_DB) {
        brakeLeg(1); hold[1].setTarget(base[1],now); enter(Kneel,now); return;
      }
      const int magnitude=std::max(SPIN_MIN_PWM,std::min(SPIN_MAX_PWM,int(remaining)));
      output(1,HEAD_SIGN[1]*magnitude);
      return;
    }
    if(stage==Kneel || stage==Rise) {
      bool arrived=true;
      for(int i=0;i<4;++i) {
        output(i,positionCommand(i,now,i>=2));
        if(i>=2 && (!fresh(i) || circularAbsoluteDistance(hold[i].targetADC,adc[i])>MOVE_DB))
          arrived=false;
      }
      if(arrived) {
        if(!settleActive) { settleActive=true; settleSince=now; }
        if(uint32_t(now-settleSince)>=POSE_SETTLE_MS) {
          enter(stage==Kneel ? Rise : Wave,now); return;
        }
      } else settleActive=false;
      if(uint32_t(now-stageSince)>=POSE_MAX_MS) enterFault("exercise rear pose timeout");
      return;
    }
    motionMs+=float(std::min<uint32_t>(dt,40))*speedScale;
    if(motionMs>=WAVE_DURATION_MS) { markFinished(); return; }
    if(uint32_t(now-stageSince)>=WAVE_MAX_MS) { enterFault("exercise front wave timeout"); return; }
    // Linear frequency ramp: integrate f(t) so phase stays continuous while speeding up.
    const float seconds=motionMs/1000.0f;
    const float f0=1000.0f/WAVE_SLOW_CYCLE_MS, f1=1000.0f/WAVE_FAST_CYCLE_MS;
    const float turns=f0*seconds+0.5f*(f1-f0)*seconds*seconds/(WAVE_DURATION_MS/1000.0f);
    const float swing=std::sin(6.2831853f*turns);
    for(int i=0;i<2;++i) {
      const int offset=int(std::lround(WAVE_OFFSET_ADC+(i==0?1:-1)*WAVE_AMPLITUDE_ADC*swing));
      const int target=normalizeADC(base[i]+HEAD_SIGN[i]*offset);
      goalADC[i]=target;
      const int error=circularSignedDelta(target,adc[i]);
      const int command=!fresh(i) || std::abs(error)<=WAVE_DB ? 0 :
        (error>0?1:-1)*std::max(WAVE_MIN_PWM,std::min(WAVE_MAX_PWM,int(std::lround(std::abs(error)*1.35f))));
      output(i,command);
    }
    for(int i=2;i<4;++i) output(i,positionCommand(i,now,false));
  }
  void cancel() override { ActionSupport::cancel(); spinPrimed=false; motionMs=0; }
  const char* phase() override {
    if(cancelled) return "CANCELLED";
    if(finished) return fault ? "FAULT" : "DONE";
    static constexpr const char* phases[]={"ARM_1080","REAR_KNEEL","REAR_RISE","FRONT_WAVE"};
    return phases[stage];
  }
  bool validate() override {
    return SPIN_TRAVEL_ADC==3*ADC_PERIOD && SPIN_MIN_PWM>0 && SPIN_MIN_PWM<=SPIN_MAX_PWM &&
      SPIN_MAX_PWM<=255 && KNEEL_ADC>MOVE_DB && KNEEL_ADC<ADC_PERIOD/2 &&
      RISE_ADC>MOVE_DB && RISE_ADC<ADC_PERIOD/2 && WAVE_AMPLITUDE_ADC>WAVE_DB &&
      WAVE_OFFSET_ADC>=WAVE_AMPLITUDE_ADC && WAVE_OFFSET_ADC+WAVE_AMPLITUDE_ADC<ADC_PERIOD/2 &&
      WAVE_FAST_CYCLE_MS>0 && WAVE_FAST_CYCLE_MS<WAVE_SLOW_CYCLE_MS && WAVE_DURATION_MS>0 &&
      isfinite(speedScale) && speedScale>=ActionPolicy::MIN_SPEED_SCALE && speedScale<=ActionPolicy::MAX_SPEED_SCALE;
  }
  void adjustSpeed(char c) override {
    if(c=='+' || c=='-') speedScale=std::max(ActionPolicy::MIN_SPEED_SCALE,
      std::min(ActionPolicy::MAX_SPEED_SCALE,speedScale+(c=='+'?1:-1)*ActionPolicy::SPEED_STEP));
    else if(c>='1' && c<='3') speedScale=ActionPolicy::SPEED_PRESETS[c-'1'];
  }
  void printParameters() override {
    Console.printf("Exercise: RF headward 1080deg=%ld ADC; rear kneel=%d rise=%d ADC; front offset/amp=%d/%d ADC; wave %.0fms %.0f->%.0fms/cycle\n",
      SPIN_TRAVEL_ADC,KNEEL_ADC,RISE_ADC,WAVE_OFFSET_ADC,WAVE_AMPLITUDE_ADC,
      double(WAVE_DURATION_MS),double(WAVE_SLOW_CYCLE_MS),double(WAVE_FAST_CYCLE_MS));
  }

 private:
  friend struct ExerciseProbe;
  enum Stage { Spin,Kneel,Rise,Wave } stage=Spin;
  static constexpr int HEAD_SIGN[4]={1,-1,1,-1};
  static constexpr long SPIN_TRAVEL_ADC=3L*BoardConfig::ADC_PERIOD;
  static constexpr int SPIN_MIN_PWM=120,SPIN_MAX_PWM=210,MOVE_DB=20;
  static constexpr uint32_t SPIN_MAX_MS=15000,SPIN_SAMPLE_GAP_MS=250;
  // GreetAction坐姿500 ADC，RISE实际相对行程600 ADC，移动PWM80..220（近目标减力）/保持160..210。
  static constexpr int KNEEL_ADC=500,RISE_ADC=600;
  static constexpr uint32_t POSE_MAX_MS=3000,POSE_SETTLE_MS=100;
  // 沿用招手的朝头范围50..1100 ADC，双前腿相位相反；默认运动时间8秒。
  static constexpr int WAVE_OFFSET_ADC=575,WAVE_AMPLITUDE_ADC=525;
  static constexpr int WAVE_MIN_PWM=100,WAVE_MAX_PWM=210,WAVE_DB=10;
  static constexpr float WAVE_DURATION_MS=8000,WAVE_SLOW_CYCLE_MS=1600,WAVE_FAST_CYCLE_MS=400;
  static constexpr uint32_t WAVE_MAX_MS=30000;
  RearPositionHold hold[4];
  int base[4]{},spinPrevious=0;
  long spinTravel=0;
  bool spinPrimed=false,settleActive=false;
  uint32_t stageSince=0,settleSince=0,lastSpinSample=0;
  float motionMs=0,speedScale=1;
  bool fresh(int i) const {
    return adcFilterReady[i] && adcCandidateAcceptedThisTick[i] &&
      !adcLargeJumpRejectedThisTick[i] && !adcRecoveryPending[i];
  }
  void output(int i,int command) {
    if(command==0) brakeLeg(i);
    else {
      HardwareAccess::driveADC(i,command*BoardConfig::HOME_ADC_RESPONSE_SIGN[i]);
      adcCommand[i]=command;
    }
  }
  int positionCommand(int i,uint32_t now,bool moving) {
    goalADC[i]=hold[i].targetADC;
    RearPositionHold::Config c;
    // 到位阶段使用20 ADC捕获；近目标降低最低力度，避免强推反复越过目标。
    c.innerADC=moving?MOVE_DB:4; c.outerADC=moving?30:12;
    const int distance=circularAbsoluteDistance(hold[i].targetADC,adc[i]);
    c.minimumPWM=moving?(distance>100?200:80):160; c.maximumPWM=moving?220:210;
    return hold[i].command(adc[i],fresh(i),now,c);
  }
  void enter(Stage next,uint32_t now) {
    stage=next; stageSince=now; settleActive=false; motionMs=0;
    if(next==Kneel || next==Rise)
      for(int i=2;i<4;++i) hold[i].setTarget(base[i]+HEAD_SIGN[i]*(KNEEL_ADC-(next==Rise?RISE_ADC:0)),now);
    Console.printf("EXERCISE intro=%s\n",phase());
  }
};
