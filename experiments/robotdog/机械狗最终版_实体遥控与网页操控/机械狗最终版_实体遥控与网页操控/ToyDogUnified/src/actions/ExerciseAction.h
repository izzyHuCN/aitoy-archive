/** 复合动作借用现有静态动作实例与唯一ResetService；不复制原翻滚/倒立/行走轨迹。
 * 每个动作/翻滚重复之间归中；网络窗口只在整个组合结束后由ActionManager开启。
 * 行走按墙钟3秒，多周期直接续接；取消立即停止子动作并中止内部复位。
 */
#pragma once
#include "ActionSupport.h"
#include "ExercisePrepAction.h"
#include "../services/IResetControl.h"

class ExerciseAction final : public ActionSupport {
 public:
  ExerciseAction(Hardware& hardware,IResetControl& resetService,IAction& front,IAction& right,
                 IAction& back,IAction& left,IAction& handstand,IAction& backward,IAction& forward)
    : ActionSupport(hardware),reset(resetService),prep(hardware) {
    steps[0]={&prep,1,0,"WARMUP"};
    steps[1]={&front,2,0,"FRONT_X2"};
    steps[2]={&right,2,0,"RIGHT_X2"};
    steps[3]={&back,2,0,"BACK_X2"};
    steps[4]={&left,2,0,"LEFT_X2"};
    steps[5]={&handstand,1,0,"HANDSTAND_WAVE"};
    steps[6]={&backward,1,3000,"BACKWARD_3S"};
    steps[7]={&forward,1,3000,"FORWARD_3S"};
    steps[8]={&front,1,0,"FRONT_X1"};
    steps[9]={&back,1,0,"BACK_X1"};
  }
  const char* name() const override { return "锻炼"; }
  ActionType type() const override { return ActionType::Dance; } // 保留原t/0x8D槽位。
  uint8_t version() const override { return 1; }
  void begin(uint32_t now) override {
    startLifecycle(); index=0; repeat=0; resetting=false; startStep(now);
  }
  void update(uint32_t now,uint32_t dt) override {
    if(finished) return;
    if(resetting) {
      reset.update(now);
      if(reset.isFault()) { enterFault("exercise common reset fault"); return; }
      if(reset.isDone()) { resetting=false; startStep(now); }
      return;
    }
    auto& step=steps[index];
    if(step.wallMs && uint32_t(now-stepSince)>=step.wallMs) {
      step.action->cancel(); advance(now); return;
    }
    step.action->update(now,dt);
    if(step.action->isFault()) { step.action->cancel(); enterFault("exercise child action fault"); return; }
    if(!step.action->isFinished()) return;
    if(step.wallMs) {
      // 原步态默认一周期就结束，组合中续接到三秒；不插入归中或重新计时。
      step.action->begin(now); return;
    }
    advance(now);
  }
  void cancel() override {
    if(!finished && !resetting) steps[index].action->cancel();
    if(resetting) reset.abort();
    resetting=false; ActionSupport::cancel();
  }
  bool validate() override {
    for(auto& step : steps) if(!step.action || !step.repeats || !step.action->validate()) return false;
    return true;
  }
  const char* phase() override {
    if(cancelled) return "CANCELLED";
    if(finished) return fault?"FAULT":"DONE";
    return resetting?"EXERCISE_RESET":steps[index].label;
  }
  bool isTestHold() const override {
    return !finished && !resetting && steps[index].action->isTestHold();
  }
  void adjustSpeed(char c) override {
    if(!finished) steps[index].action->adjustSpeed(c);
  }
  void printParameters() override {
    prep.printParameters();
    Console.println("Exercise: front x2 -> right x2 -> back x2 -> left x2 -> handstand rear wave -> backward 3000ms -> forward 3000ms -> front x1 -> back x1; common reset between segments");
    if(!finished && index>0) steps[index].action->printParameters();
  }

 private:
  friend struct ExerciseProbe;
  struct Step { IAction* action=nullptr; uint8_t repeats=1; uint32_t wallMs=0; const char* label=""; };
  static constexpr uint8_t STEP_COUNT=10;
  IResetControl& reset;
  ExercisePrepAction prep;
  Step steps[STEP_COUNT];
  uint8_t index=0,repeat=0;
  bool resetting=false;
  uint32_t stepSince=0;
  void startStep(uint32_t now) {
    stepSince=now;
    Console.printf("EXERCISE step=%u/%u %s repeat=%u/%u\n",unsigned(index+1),unsigned(STEP_COUNT),
      steps[index].label,unsigned(repeat+1),unsigned(steps[index].repeats));
    steps[index].action->begin(now);
  }
  void advance(uint32_t now) {
    brakeAllHardware();
    if(++repeat>=steps[index].repeats) { repeat=0; ++index; }
    if(index>=STEP_COUNT) { markFinished(); return; }
    if(!reset.requestReset({ResetReason::AfterAction,true,true},now)) {
      enterFault("exercise common reset refused"); return;
    }
    resetting=true;
  }
};
