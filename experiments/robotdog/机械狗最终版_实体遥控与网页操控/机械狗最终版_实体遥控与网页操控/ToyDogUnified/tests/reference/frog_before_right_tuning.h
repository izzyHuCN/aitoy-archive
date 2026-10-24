/** 蛙跳：后腿采用桌面frogj.h阶段1/2；前腿小幅抬起，落地时原路放下。
 * WINDUP -> WINDUP-PAUSE -> FLIP -> LAND -> 原ActionManager公共复位。
 * 前腿固定ADC目标反馈，取消原2200的大行程；后腿仍按原时间/PWM执行。
 * LAND按预计落地时间回落；没有机身触地传感器。生命周期归中仍由原调度器负责。
 */
#pragma once
#include "../../src/actions/ActionSupport.h"
#include "../../src/actions/RearPositionHold.h"
#include "../../src/app/ActionPolicy.h"
class FrogBeforeRightTuning final : public ActionSupport {
 public:
  explicit FrogBeforeRightTuning(Hardware& hardware) : ActionSupport(hardware,false) {}
  const char* name() const override { return "蛙跳"; }
  ActionType type() const override { return ActionType::FrogJump; }
  uint8_t version() const override { return 1; }
  void begin(uint32_t now) override {
    startLifecycle(); resetFront(); configureTimedProgram(); timedProgram.begin(now);
    outputTimedProgram(timedProgram,now,speedScale);
  }
  void update(uint32_t now,uint32_t dt) override {
    if(finished) return;
    updateTimedProgram(timedProgram,now,dt,speedScale);
  }
  void printParameters() override {
    if(timedProgram.count==0) configureTimedProgram();
    printTimedProgram(timedProgram);
    Console.printf("Frog small front lift=%d ADC, return to initial ADC; rear windup=%.0f kick=%.0f; land=%lu motion ms\n",
                   FJ_FRONT_LIFT_ADC,double(FJ_S1_B_SPAN_ADC),
                   double(FJ_S1_B_SPAN_ADC+FJ_S2_SPAN_B),(unsigned long)FJ_FRONT_LAND_MS);
  }
  const char* phase() override { return cancelled?"CANCELLED":finished?"DONE":timedProgram.phase(); }
  bool isTestHold() const override { return timedProgram.holding; }
  void cancel() override { ActionSupport::cancel(); resetFront(); }
  bool validate() override {
    const float spans[]={FJ_S1_B_SPAN_ADC,FJ_S2_SPAN_B};
    for(float span:spans) if(!isfinite(span)||span<0||span>MAX_SPAN_ADC) return false;
    const float rates[]={FJ_S1_SPEED_B,FJ_S2_SPEED_B};
    for(float rate:rates) if(!isfinite(rate)||rate<=0||rate>MAX_SPEED_ADC_S) return false;
    if(FJ_S1_MIN_PWM<=0||FJ_S1_MIN_PWM>FJ_S1_MAX_PWM||FJ_S1_MAX_PWM>MAX_PWM||
       FJ_S2_MIN_PWM<=0||FJ_S2_MIN_PWM>FJ_S2_MAX_PWM||FJ_S2_MAX_PWM>MAX_PWM||FJ_AFTER_WINDUP_PAUSE_MS>5000) return false;
    if(FJ_FRONT_LIFT_ADC<=FJ_FRONT_OUTER_ADC || FJ_FRONT_LIFT_ADC>2000 ||
       FJ_FRONT_LAND_MS<100 || FJ_FRONT_LAND_MS>1000 || FJ_FRONT_INNER_ADC<0 ||
       FJ_FRONT_OUTER_ADC<=FJ_FRONT_INNER_ADC || FJ_FRONT_MIN_PWM<=0 ||
       FJ_FRONT_MIN_PWM>FJ_FRONT_MAX_PWM || FJ_FRONT_MAX_PWM>MAX_PWM) return false;
    for(int i=0;i<4;++i)
      if((HEAD_SIGN[i]!=1&&HEAD_SIGN[i]!=-1)||CENTER[i]<0||CENTER[i]>=ADC_PERIOD) return false;
    return isfinite(speedScale)&&speedScale>=ActionPolicy::MIN_SPEED_SCALE&&speedScale<=ActionPolicy::MAX_SPEED_SCALE;
  }
  void adjustSpeed(char c) override {
    const float previous=speedScale;
    if(c=='+'||c=='-')
      speedScale=std::max(ActionPolicy::MIN_SPEED_SCALE,std::min(ActionPolicy::MAX_SPEED_SCALE,
                         speedScale+(c=='+'?ActionPolicy::SPEED_STEP:-ActionPolicy::SPEED_STEP)));
    else if(c>='1'&&c<='3') speedScale=ActionPolicy::SPEED_PRESETS[c-'1'];
    if(!validate()) speedScale=previous;
    Console.printf("%s speedScale=%.2f\n",name(),speedScale);
  }
 private:
  TimedLegProgram timedProgram;
  const int HEAD_SIGN[4]={+1,-1,+1,-1};
  const float MAX_SPAN_ADC=4000.0f,MAX_SPEED_ADC_S=100000.0f;
  float speedScale=1.0f;
  bool STAGE1_ON=true,STAGE2_ON=true;
  // 前腿抬幅独立调参；300 ADC约为小幅抬腿，机械角度以实机标定为准。
  const int FJ_FRONT_LIFT_ADC = 1000;
  const uint32_t FJ_FRONT_LAND_MS=220;
  // 沿用本工程当前前腿移动力度，不套用参考文件的前腿整圈动作。
  const int FJ_FRONT_MIN_PWM=210,FJ_FRONT_MAX_PWM=230;
  const int FJ_FRONT_INNER_ADC=8,FJ_FRONT_OUTER_ADC=16;
  RearPositionHold frontHold[2];
  bool frontReady[2]={};
  int frontBase[2]={},frontStage[2]={-1,-1};
  int kickStageIndex=0,landStageIndex=0;
  // frogj.h的后腿BR_S1/S2参数对应迁移为FJ_S1/S2；不移植第三阶段。
  float FJ_S1_B_SPAN_ADC=750.0f;
  const float FJ_S1_SPEED_B=4500.0f;
  const int FJ_S1_MIN_PWM=230,FJ_S1_MAX_PWM=255;
  const uint32_t FJ_AFTER_WINDUP_PAUSE_MS=100;
  float FJ_S2_SPAN_B=800.0f;
  const float FJ_S2_SPEED_B=2500.0f;
  const int FJ_S2_MIN_PWM=200,FJ_S2_MAX_PWM=235;
  void configureTimedProgram() {
    timedProgram.clear();
    const float wb=1000*FJ_S1_B_SPAN_ADC/FJ_S1_SPEED_B;
    auto& wind=timedProgram.add("WINDUP",wb,0,STAGE1_ON);
    for(int i=2;i<4;++i) wind.pulse(i,HEAD_SIGN[i],wb,FJ_S1_MIN_PWM,FJ_S1_MAX_PWM,0,false,10);
    if(FJ_AFTER_WINDUP_PAUSE_MS) timedProgram.add("WINDUP-PAUSE",0,FJ_AFTER_WINDUP_PAUSE_MS);
    const float fb=1000*(FJ_S1_B_SPAN_ADC+FJ_S2_SPAN_B)/FJ_S2_SPEED_B;
    kickStageIndex=timedProgram.count;
    auto& flip=timedProgram.add("FLIP",fb,0,STAGE2_ON);
    for(int i=2;i<4;++i) flip.pulse(i,-HEAD_SIGN[i],fb,FJ_S2_MIN_PWM,FJ_S2_MAX_PWM,0,false,20);
    landStageIndex=timedProgram.count;
    timedProgram.add("LAND",float(FJ_FRONT_LAND_MS));
  }
  void resetFront() {
    for(int i=0;i<2;++i) {
      frontHold[i].reset(); frontReady[i]=false; frontBase[i]=0; frontStage[i]=-1;
    }
  }
  int timedLegCommand(TimedLegProgram& program,int i,uint32_t now,float wall,float speed) override {
    if(i>=2) return ActionSupport::timedLegCommand(program,i,now,wall,speed);
    const bool fresh=adcFilterReady[i] && adcCandidateAcceptedThisTick[i] &&
                     !adcLargeJumpRejectedThisTick[i] && !adcRecoveryPending[i];
    if(!frontReady[i]) {
      if(!fresh) return 0;
      frontReady[i]=true; frontBase[i]=adc[i];
    }
    if(program.index!=kickStageIndex && program.index!=landStageIndex) return 0;
    if(frontStage[i]!=program.index) {
      frontStage[i]=program.index;
      frontHold[i].setTarget(frontBase[i]+(program.index==kickStageIndex ? HEAD_SIGN[i]*FJ_FRONT_LIFT_ADC : 0),now);
    }
    RearPositionHold::Config c;
    c.innerADC=FJ_FRONT_INNER_ADC; c.outerADC=FJ_FRONT_OUTER_ADC;
    c.minimumPWM=FJ_FRONT_MIN_PWM; c.maximumPWM=FJ_FRONT_MAX_PWM;
    c.confirmMS=0; c.filterMS=15; c.kp=1.0f; c.kd=0.03f; c.risePWMPerSecond=3000;
    return frontHold[i].command(adc[i],fresh,now,c);
  }
};
