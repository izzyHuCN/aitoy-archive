/** ActionSupport：迁移动作共用硬件门面与完成标记。
 * 旧动作命令通过sourceMotorDir转成基准命令，保证相同u的实际电气PWM不变。
 * 不包含任何复位函数；结束/取消只停止输出，由ActionManager调用ResetService。
 */
#pragma once
#include "IAction.h"
#include "LegTimePlan.h"
#include "TimedLegProgram.h"
#include "../hardware/HardwareAccess.h"
#include <cmath>
#include <algorithm>
using std::isfinite;
class ActionSupport : public IAction, protected HardwareAccess {
  friend struct TimeControlProbe;
 public:
  explicit ActionSupport(Hardware& hardware, bool oldDirection = false)
      : HardwareAccess(hardware), oldProfile(oldDirection) {}
  bool isFinished() const override {
    return finished;
  }
  bool isFault() const override {
    return fault;
  }
  void cancel() override {
    brakeAllHardware();
    finished = true;
    cancelled = true;
  }

 protected:
  bool finished = true, fault = false, cancelled = false;
  LegTimePlan legTime[4];
  // Default is exactly the timed plan. Greeting alone overrides rear holding;
  // its feedback never affects advance(), the front legs or other actions.
  virtual int timedLegCommand(TimedLegProgram& program, int i, uint32_t now,
                              float wall, float speed) {
    (void)now;
    return program.stages[program.index].legs[i].command(wall,program.motionElapsed,speed);
  }
  // Used only by the eight special actions. Walking/turning do not call it.
  void outputTimedProgram(TimedLegProgram& timedProgram, uint32_t now, float speed) {
    if (timedProgram.index >= timedProgram.count || timedProgram.holding) {
      brakeAllHardware();
      return;
    }
    const auto& stage = timedProgram.stages[timedProgram.index];
    const float wall = float(uint32_t(now-timedProgram.wallStart));
    for (int i=0;i<4;++i) {
      const auto& plan = stage.legs[i];
      legTime[i].route = plan.direction; // Diagnostic direction; never read by execution.
      const int command = timedLegCommand(timedProgram,i,now,wall,speed);
      if (plan.shape == TimedLegProgram::Coast && wall < plan.coastDelay) {
        electric(i,0);
        adcCommand[i]=0;
      } else if (command == 0) {
        brakeLeg(i);
      } else {
        // Fixed wiring polarity, identical to the original front/back-roll mapping.
        HardwareAccess::driveADC(i, command*BoardConfig::HOME_ADC_RESPONSE_SIGN[i]);
        adcCommand[i]=command;
      }
    }
  }
  void updateTimedProgram(TimedLegProgram& timedProgram, uint32_t now, uint32_t dt, float speed) {
    if (timedProgram.advance(now,dt,speed)) markFinished();
    else outputTimedProgram(timedProgram,now,speed);
  }
  void printTimedProgram(const TimedLegProgram& timedProgram) {
    Console.printf("%s: independent time/PWM stages; actual-position reset before/after\n",name());
    for (int j=0;j<timedProgram.count;++j) {
      const auto& s=timedProgram.stages[j];
      Console.printf("%s motion=%.0fms wall=%.0fms\n",s.name,s.motionDuration,s.wallDuration);
      for (int i=0;i<4;++i) {
        const auto& p=s.legs[i];
        Console.printf(" leg%d dir=%d delay=%.0f run=%.0f PWM=%d..%d clock=%s\n",i,p.direction,p.delay,p.duration,p.minimum,p.maximum,p.wallClock?"wall":"motion");
      }
    }
  }
  void startLifecycle() {
    for (auto& plan : legTime) plan = LegTimePlan{};
    finished = false;
    fault = false;
    cancelled = false;
  }
  void markFinished() {
    brakeAllHardware();
    finished = true;
  }
  void enterFault(const char* reason) {
    Console.printf("FAULT action=%s reason=%s\n", name(), reason);
    releaseAllHardware();
    fault = true;
    finished = true;
  }
  void driveADC(int i, int u) {
    const int sourceSign = oldProfile ? -1 : BoardConfig::motorDir[i];
    HardwareAccess::driveADC(i, u * sourceSign * BoardConfig::motorDir[i]);
  }

 private:
  bool oldProfile;
};
