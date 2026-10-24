/** PeeAction：撒尿动作；参数值和阶段公式从 复位最终+撒尿1最终.txt 迁移。
 * 执行：右后腿原时间/PWM；左前/右前/左后用ADC目标+PWM拉回支撑。
 * 时间：阶段轨迹按dt×本动作speedScale；墙钟停顿/保护按now差值，不能只凭_MS后缀判断。
 * 左后抖动按原时间在初始ADC中心±幅度切目标，不能随下沉重新捕获中心。
 * 到位使用原双路255刹车，偏离后主动拉回；阶段只由时间推进，不等腿。
 * 调参只修改本类参数；所有生命周期复位由ActionManager统一执行。
 */
#pragma once
#include "ActionSupport.h"
#include "RearPositionHold.h"
#include "../app/ActionPolicy.h"
class PeeAction final : public ActionSupport {
 public:
  explicit PeeAction(Hardware& hardware) : ActionSupport(hardware, true) {}

  const char* name() const override {
    return "撒尿";
  }
  ActionType type() const override {
    return ActionType::Pee;
  }
  uint8_t version() const override {
    return 1;
  }
  /** now=当前millis；公共复位已完成后进入轨迹，初始化本次缓存，无等待。 */
  void begin(uint32_t now) override {
    startLifecycle();
    for(auto& hold : supportHold) hold.reset();
    configureTimedProgram();
    timedProgram.begin(now);
    outputTimedProgram(timedProgram,now,speedScale);
  }
  /** now/dt=墙钟及实际tick间隔（ms）；单次有限推进，不等待腿到位。 */
  void update(uint32_t now, uint32_t dt) override {
    if (finished) return;
    updateTimedProgram(timedProgram,now,dt,speedScale);
  }
  /** 输出本动作实际参数/时间计划，不改变PWM，日志缓存可丢弃。 */
  void printParameters() override {
    if(timedProgram.count==0) configureTimedProgram();
    printTimedProgram(timedProgram);
    Console.printf("PEE support PWM LF/RF/LB=%d..%d/%d..%d/%d..%d; fixed initial targets ADC=%d/%d/%d; ready=%d/%d/%d; no stage wait\n",
                   PEE_SUPPORT_MIN_PWM[0],PEE_SUPPORT_MAX_PWM[0],
                   PEE_SUPPORT_MIN_PWM[1],PEE_SUPPORT_MAX_PWM[1],
                   PEE_SUPPORT_MIN_PWM[2],PEE_SUPPORT_MAX_PWM[2],
                   supportTargetADC[0],supportTargetADC[1],supportTargetADC[2],
                   supportHold[0].captured?1:0,supportHold[1].captured?1:0,supportHold[2].captured?1:0);
    Console.printf("PEE LB shake: same initial center, +/- %d ADC; PWM %d..%d; half=%lu ms brake=%lu ms\n",
                   LB_SHAKE_HALF_AMPLITUDE_ADC,PEE_SHAKE_MIN_PWM,LB_SHAKE_PWM,
                   (unsigned long)LB_SHAKE_HALF_PERIOD_MS,(unsigned long)LB_SHAKE_BRAKE_MS);
  }
  const char* phase() override { return cancelled ? "CANCELLED" : finished ? "DONE" : timedProgram.phase(); }
  /** 立即刹车并作废当前阶段；下一次begin从动作起点重新初始化，速度/调参保留。 */
  void cancel() override {
    ActionSupport::cancel();
    for(auto& hold : supportHold) hold.reset();
    state = ST_MANUAL_BRAKE;
    stateStart = millis();
  }
  /** 合法返回true；起动及调速前校验，失败不驱动，保留原边界。 */
  bool validate() override {
    for(float rate : TIMED_NOMINAL_RATE) if(!isfinite(rate) || rate<=0) return false;
    for(int i=0;i<3;++i)
      if(PEE_SUPPORT_MIN_PWM[i]<0 || PEE_SUPPORT_MIN_PWM[i]>PEE_SUPPORT_MAX_PWM[i] ||
         PEE_SUPPORT_MAX_PWM[i]>255) return false;
    if(PEE_SHAKE_MIN_PWM<0 || PEE_SHAKE_MIN_PWM>LB_SHAKE_PWM ||
       !isfinite(PEE_SHAKE_KP) || PEE_SHAKE_KP<=0 ||
       !isfinite(PEE_SHAKE_RAMP_PWM_PER_SECOND) || PEE_SHAKE_RAMP_PWM_PER_SECOND<=0) return false;
    rebuildTiming();
    return actionConfigurationValid();
  }
  void adjustSpeed(char c) override {
    float old = speedScale;
    if (c == '+' || c == '-')
      speedScale = std::max(
          ActionPolicy::MIN_SPEED_SCALE,
          std::min(ActionPolicy::MAX_SPEED_SCALE,
                   speedScale + (c == '+' ? ActionPolicy::SPEED_STEP : -ActionPolicy::SPEED_STEP)));
    else if (c >= '1' && c <= '3')
      speedScale = ActionPolicy::SPEED_PRESETS[c - '1'];
    if (!validate())
      speedScale = old;
    Console.printf("%s speedScale=%.2f\n", name(), speedScale);
  }

 private:
  TimedLegProgram timedProgram;
  RearPositionHold supportHold[3];
  int supportTargetADC[3] = {};
  int shakeStageIndex=0;
  // 左前/右前/左后独立保持力度；到位刹车，偏移后PWM拉回，不持续顶住。
  const int PEE_SUPPORT_MIN_PWM[3] = {80, 80, 80};
  const int PEE_SUPPORT_MAX_PWM[3] = {200, 200, 200};
  // 左后抖动跟踪力度；中心固定，目标按原50ms半周期切换±25ADC。
  const int PEE_SHAKE_MIN_PWM = 80;
  const float PEE_SHAKE_KP = 8.0f;
  const float PEE_SHAKE_RAMP_PWM_PER_SECOND = 6000.0f;
  // Initial time conversion estimate from the original 4500 ADC/s roll reference.
  // These four independent constants need mechanical calibration for exact angles.
  const float TIMED_NOMINAL_RATE[4] = {4500,4500,4500,4500};
  float pulseTime(int i, float span, int minimum, int maximum) const {
    const float mean = 0.5f*float(minimum+maximum)/255.0f;
    return span <= 0 || mean <= 0 ? 0 : 1000.0f*span/(TIMED_NOMINAL_RATE[i]*mean);
  }
  void configureTimedProgram() {
    timedProgram.clear();

    auto& lunge=timedProgram.add("LUNGE",0,LUNGE_MAX_MS);
    for(int i=0;i<4;++i) if(PEE_LUNGE_AMP_ADC[i]>LUNGE_DEADBAND)
      lunge.pulse(i,HEAD_SIGN[i]*(i==0?1:-1),pulseTime(i,PEE_LUNGE_AMP_ADC[i],LUNGE_MIN_PWM,LUNGE_MAX_PWM),LUNGE_MIN_PWM,LUNGE_MAX_PWM,0,true,10);
    auto& prep=timedProgram.add("LIFT-PREP",0,LIFT_PREP_MS);
    prep.pulse(3,-HEAD_SIGN[3],pulseTime(3,float(liftFront-PEE_LUNGE_RB_AMP_ADC),SWING_MIN_PWM,SWING_MAX_PWM),SWING_MIN_PWM,SWING_MAX_PWM,0,true,10);
    auto& lift=timedProgram.add("LIFT",float(PEE_SWING_CYCLES)*swingCycleMs);
    const int swingPWM=constrain(int(lroundf(255*3.14159265f*float(liftRear-liftFront)*1000/(float(swingCycleMs)*TIMED_NOMINAL_RATE[3]))),SWING_MIN_PWM,SWING_MAX_PWM);
    lift.oscillate(3,-HEAD_SIGN[3],float(PEE_SWING_CYCLES)*swingCycleMs,float(swingCycleMs),SWING_MIN_PWM,swingPWM);
    auto& rear=timedProgram.add("RB-REAR",0,RB_REAR_MOVE_MS);
    rear.pulse(3,-HEAD_SIGN[3],pulseTime(3,float(liftRear-liftFront),SWING_MIN_PWM,SWING_MAX_PWM),SWING_MIN_PWM,SWING_MAX_PWM,0,true,15);
    shakeStageIndex=timedProgram.count;
    auto& shake=timedProgram.add("LB-SHAKE",0,LB_SHAKE_DURATION_MS);
    shake.oscillate(2,1,float(LB_SHAKE_DURATION_MS),float(LB_SHAKE_HALF_PERIOD_MS),LB_SHAKE_PWM,LB_SHAKE_PWM,TimedLegProgram::Shake,true,LB_SHAKE_BRAKE_MS);
  }

  int timedLegCommand(TimedLegProgram& program, int i, uint32_t now,
                      float wall, float speed) override {
    const auto& leg=program.stages[program.index].legs[i];
    if(i==3) return leg.command(wall,program.motionElapsed,speed); // Original RB action.
    const bool fresh=adcFilterReady[i] && adcCandidateAcceptedThisTick[i] &&
                     !adcLargeJumpRejectedThisTick[i] && !adcRecoveryPending[i];
    auto& hold=supportHold[i];
    if(!hold.captured) {
      if(!fresh) return 0;
      // Capture once before this leg moves. Front targets retain the original
      // lunge offsets; LB's ignored 5-count lunge stays at its initial ADC.
      const int offset=program.index==0 && PEE_LUNGE_AMP_ADC[i]>LUNGE_DEADBAND
                       ? HEAD_SIGN[i]*(i==0?1:-1)*PEE_LUNGE_AMP_ADC[i] : 0;
      supportTargetADC[i]=normalizeADC(adc[i]+offset);
      hold.setTarget(supportTargetADC[i],now);
    }
    if(program.index==0) {
      const int planned=leg.command(wall,program.motionElapsed,speed);
      if(planned!=0) return fresh ? planned : 0; // Preserve original preparation pulse.
    }
    RearPositionHold::Config c;
    c.minimumPWM=PEE_SUPPORT_MIN_PWM[i]; c.maximumPWM=PEE_SUPPORT_MAX_PWM[i];
    c.innerADC=LOCK_DEADBAND; c.outerADC=SUPPORT_CAPTURE_DEADBAND;
    c.kp=SUPPORT_CAPTURE_KP;
    hold.targetADC=supportTargetADC[i]; // No adopting a sagged/overshot position.
    if(i==2 && program.index==shakeStageIndex) {
      const uint32_t elapsed=uint32_t(now-program.wallStart);
      const uint32_t half=elapsed/LB_SHAKE_HALF_PERIOD_MS;
      const uint32_t within=elapsed%LB_SHAKE_HALF_PERIOD_MS;
      if(within>=LB_SHAKE_HALF_PERIOD_MS-LB_SHAKE_BRAKE_MS)
        return hold.command(adc[i],false,now,c); // Keep original 10ms brake tail.
      hold.targetADC=normalizeADC(supportTargetADC[i]+((half&1U)?-1:1)*LB_SHAKE_HALF_AMPLITUDE_ADC);
      c.minimumPWM=PEE_SHAKE_MIN_PWM; c.maximumPWM=LB_SHAKE_PWM;
      c.innerADC=LB_SHAKE_DEADBAND; c.outerADC=LB_SHAKE_DEADBAND+1;
      // Short alternating targets: no 50ms static confirmation, target-error
      // filter or derivative of the target. Arrival/crossing still brakes now.
      c.confirmMS=0; c.filterMS=0; c.kd=0; c.kp=PEE_SHAKE_KP;
      c.risePWMPerSecond=PEE_SHAKE_RAMP_PWM_PER_SECOND;
    }
    return hold.command(adc[i],fresh,now,c);
  }

  // 朝头/朝尾的ADC符号，数组LF/RF/LB/RB；值只能±1，不随speedScale变化。
  const int HEAD_SIGN[4] = {+1, -1, +1, -1};
  // 单次阶段dt裁剪上限（真实ms），避免卡顿后轨迹一次跳太远；随后乘speedScale，默认40。
  const uint32_t GAIT_DT_MAX_MS = 40;
  // 阶段枚举；动作不调用公共复位。
  enum ResetState {
    ST_RELEASED,
    ST_POWER_WAIT,
    ST_HOMING,
    ST_FINAL_BRAKE,
    ST_CENTER_HOLD,
    ST_ACTING,
    ST_ACTION_DONE,
    ST_MANUAL_BRAKE,
    ST_FAULT
  };
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  float target[4] = {};

  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t actionStartWall = 0;
  // 阶段枚举；动作不调用公共复位。
  enum PeeStage {
    PEE_LUNGE,
    PEE_LIFT_PREP,
    PEE_LIFT,
    PEE_RB_REAR,
    PEE_LB_SHAKE,
    PEE_HOME,
    PEE_DONE
  };
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int GAIT_HOLD_FAST_PWM = 255;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int GAIT_HOLD_SLOW_PWM = 250;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int GAIT_HOLD_ZONE_FAST = 800;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int GAIT_HOLD_ZONE_MID = 300;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int GAIT_HOLD_ZONE_SLOW = 100;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float KP_TRACK = 1.35f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int MIN_PWM = 220;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int MOVE_DEADBAND = 4;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HOLD_DEADBAND = 12;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int LOCK_DEADBAND = 6;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float LOCK_KP = 2.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int LOCK_MIN_PWM = 80;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int LOCK_MAX_PWM = 220;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int SUPPORT_CAPTURE_DEADBAND = 20;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float SUPPORT_CAPTURE_KP = 1.5f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int SUPPORT_CAPTURE_MIN_PWM = 80;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int SUPPORT_CAPTURE_MAX_PWM = 200;
  // 毫秒参数；本段墙钟或轨迹用途见调用处及时间词典，不能统一除以speedScale；调大延长对应段。
  const uint32_t ACTION_RUN_MS = 0;
  // 本动作独立速度倍率；默认见右侧，调大缩短轨迹时间，墙钟超时/停顿不自动缩短；范围见validate。
  float speedScale = 1.0f;
  // 12位ADC目标软限位0..4095；仅校验，不改变原驱动公式，不受speedScale影响。
  const int SOFT_ADC_MIN = 60;
  // 12位ADC目标软限位0..4095；仅校验，不改变原驱动公式，不受speedScale影响。
  const int SOFT_ADC_MAX = 4035;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const int PEE_LUNGE_LF_AMP_ADC = 200;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const int PEE_LUNGE_RF_AMP_ADC = 80;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const int PEE_LUNGE_LB_AMP_ADC = 5;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const int PEE_LUNGE_RB_AMP_ADC = 100;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const int PEE_LUNGE_AMP_ADC[4] = {PEE_LUNGE_LF_AMP_ADC, PEE_LUNGE_RF_AMP_ADC,
                                    PEE_LUNGE_LB_AMP_ADC, PEE_LUNGE_RB_AMP_ADC};
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float LUNGE_KP = 2.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int LUNGE_MIN_PWM = 190, LUNGE_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int LUNGE_DEADBAND = 18;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t LUNGE_MAX_MS = 800;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  int liftFront = 500;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  int liftRear = 1160;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int LIFT_REAR_HARD_MAX = 1500;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  const uint32_t LIFT_PREP_MS = 400;
  // 保护/告警墙钟毫秒；不随speedScale变；到时处理按原函数（继续/告警/刹车）保留。
  const uint32_t LIFT_PREP_MAX_MS = 1000;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int LIFT_ENTRY_DEADBAND = 15;
  // 完整往复周期数，正整数；调大延长动作，单周期时间另由CYCLE_MS和speedScale确定。
  const int PEE_SWING_CYCLES = 3;
  // 阶段时间轴毫秒；按dt×speedScale推进，倍率大实际时间短；调大延长本段，范围见validate。
  uint32_t swingCycleMs = 700;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  const uint32_t SWING_HALF_TIMEOUT_MARGIN_MS = 600;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float SWING_KP = 1.4f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int SWING_MIN_PWM = 120, SWING_MAX_PWM = 220;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int SWING_DEADBAND = 5;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int RB_REAR_SEAT_DB = 10;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  const uint32_t RB_REAR_MOVE_MS = 400;
  // 保护/告警墙钟毫秒；不随speedScale变；到时处理按原函数（继续/告警/刹车）保留。
  const uint32_t RB_REAR_MAX_MS = 1200;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  const uint32_t LB_SHAKE_DURATION_MS = 3000;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  const uint32_t LB_SHAKE_HALF_PERIOD_MS = 50;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  const uint32_t LB_SHAKE_BRAKE_MS = 10;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int LB_SHAKE_PWM = 255;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const int LB_SHAKE_HALF_AMPLITUDE_ADC = 25;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int LB_SHAKE_DEADBAND = 3;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  float liftMid = 0.0f;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  float liftHalfAmp = 0.0f;
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool supportLocked[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool lungeLocked[4] = {};
  // 运行时冻结方向/响应符号；由当前动作入口确定，不修改板级接线映射。
  int8_t lungeApproachSign[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool swingToRear = true;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  int swingCyclesDone = 0;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float swingSegmentStart = 0.0f;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t swingSegmentWallStart = 0;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  float lbShakeCenterADC = 0.0f;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long rbUnwrappedADC = 0;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  int rbPreviousADC = 0;
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool rbUnwrapReady = false;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float rbTransitionStart = 0.0f;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  PeeStage peeStage = PEE_DONE;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t peeStageWallStart = 0;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float peeStageMs = 0.0f;
  ResetState state = ST_CENTER_HOLD;
  uint32_t stateStart = 0;
  /** rebuildTiming：原阶段/轨迹步骤；主循环调用，有限执行。 */
  void rebuildTiming() {
    liftMid = 0.5f * (float)(liftFront + liftRear);
    liftHalfAmp = 0.5f * (float)(liftRear - liftFront);
  }
  /** lungeTarget：原阶段/轨迹步骤；主循环调用，有限执行。 */
  float lungeTarget(int i) {
    float signedAmp = i == 0 ? (float)PEE_LUNGE_AMP_ADC[i] : -(float)PEE_LUNGE_AMP_ADC[i];
    return (float)CENTER[i] + HEAD_SIGN[i] * signedAmp;
  }
  /** rbRearGoal：原阶段/轨迹步骤；主循环调用，有限执行。 */
  float rbRearGoal(float rearOff) {
    return (float)normalizeADC((int)lroundf((float)CENTER[3] + HEAD_SIGN[3] * (-rearOff)));
  }
  /** goalInsideSoftRange：原阶段/轨迹步骤；主循环调用，有限执行。 */
  bool goalInsideSoftRange(float goal) {
    return goal >= (float)SOFT_ADC_MIN && goal <= (float)SOFT_ADC_MAX;
  }
  /** printConfigRangeHints：原阶段/轨迹步骤；主循环调用，有限执行。 */
  void printConfigRangeHints() {
    Console.println("CONFIG FAIL: 有参数超出允许范围（括号内是允许区间，逐项对照）：");
    Console.printf(
        "  liftFront=%d (>=60)   liftRear=%d (>= liftFront+60, 硬上限 %d；可用 0~%d 或 %d~%d)\n",
        liftFront, liftRear, LIFT_REAR_HARD_MAX, SOFT_ADC_MAX - CENTER[3],
        ADC_PERIOD + SOFT_ADC_MIN - CENTER[3], LIFT_REAR_HARD_MAX);
    Console.printf("  RB端点：front=%d rear=%d（两者都必须在 %d~%d）\n",
                   (int)lroundf(rbRearGoal((float)liftFront)),
                   (int)lroundf(rbRearGoal((float)liftRear)), SOFT_ADC_MIN, SOFT_ADC_MAX);
    Console.printf("  swingCycleMs=%lu (150~1200)   PEE_SWING_CYCLES=%d (1~10)\n",
                   (unsigned long)swingCycleMs, PEE_SWING_CYCLES);
    Console.printf(
        "  PEE_LUNGE_AMP_ADC LF/RF/LB/RB=%d/%d/%d/%d  目标=%d/%d/%d/%d（都要在 %d~%d 内）\n",
        PEE_LUNGE_AMP_ADC[0], PEE_LUNGE_AMP_ADC[1], PEE_LUNGE_AMP_ADC[2], PEE_LUNGE_AMP_ADC[3],
        (int)lroundf(lungeTarget(0)), (int)lroundf(lungeTarget(1)), (int)lroundf(lungeTarget(2)),
        (int)lroundf(lungeTarget(3)), SOFT_ADC_MIN, SOFT_ADC_MAX);
    Console.printf("  LB抖动：center=%d range=%d..%d amp=%d deadband=%d（都要在 %d~%d 内）\n",
                   (int)lroundf(lungeTarget(2)),
                   (int)lroundf(lungeTarget(2) - LB_SHAKE_HALF_AMPLITUDE_ADC),
                   (int)lroundf(lungeTarget(2) + LB_SHAKE_HALF_AMPLITUDE_ADC),
                   LB_SHAKE_HALF_AMPLITUDE_ADC, LB_SHAKE_DEADBAND, SOFT_ADC_MIN, SOFT_ADC_MAX);
    Console.printf("  SOFT_ADC_MIN/MAX=%d/%d（调 MAX 会同时放宽 liftRear 的实际上限）\n",
                   SOFT_ADC_MIN, SOFT_ADC_MAX);
  }
  /** actionConfigChecks：原阶段/轨迹步骤；主循环调用，有限执行。 */
  bool actionConfigChecks() {
    rebuildTiming();
    for (int i = 0; i < 4; i++) {
      if (HEAD_SIGN[i] != 1 && HEAD_SIGN[i] != -1)
        return false;
      if (PEE_LUNGE_AMP_ADC[i] <= 0)
        return false;
      if (CENTER[i] < SOFT_ADC_MIN + 60 || CENTER[i] > SOFT_ADC_MAX - 60)
        return false;
      float lungeGoal = lungeTarget(i);
      if (lungeGoal < (float)SOFT_ADC_MIN || lungeGoal > (float)SOFT_ADC_MAX)
        return false;
    }
    if (SOFT_ADC_MIN < 0 || SOFT_ADC_MAX >= ADC_PERIOD || SOFT_ADC_MIN >= SOFT_ADC_MAX)
      return false;
    if (liftFront < 60 || liftRear < liftFront + 60 || liftRear > LIFT_REAR_HARD_MAX)
      return false;
    float rbFrontGoal = rbRearGoal((float)liftFront);
    float rbBackGoal = rbRearGoal((float)liftRear);
    if (!goalInsideSoftRange(rbFrontGoal) || !goalInsideSoftRange(rbBackGoal))
      return false;
    if (PEE_SWING_CYCLES < 1 || PEE_SWING_CYCLES > 10)
      return false;
    if (swingCycleMs < 150 || swingCycleMs > 1200)
      return false;
    float lbShakeLow = lungeTarget(2) - (float)LB_SHAKE_HALF_AMPLITUDE_ADC;
    float lbShakeHigh = lungeTarget(2) + (float)LB_SHAKE_HALF_AMPLITUDE_ADC;
    if (!goalInsideSoftRange(lbShakeLow) || !goalInsideSoftRange(lbShakeHigh))
      return false;
    return LUNGE_KP > 0.0f && LUNGE_MIN_PWM > 0 && LUNGE_MIN_PWM <= LUNGE_MAX_PWM &&
           LUNGE_DEADBAND >= 0 && LUNGE_MAX_MS > 0 && SWING_KP > 0.0f && SWING_MIN_PWM > 0 &&
           SWING_MIN_PWM <= SWING_MAX_PWM && SWING_DEADBAND >= 0 && LIFT_PREP_MS > 0 &&
           LIFT_PREP_MS < LIFT_PREP_MAX_MS && LIFT_ENTRY_DEADBAND >= SWING_DEADBAND &&
           RB_REAR_SEAT_DB >= SWING_DEADBAND && RB_REAR_MOVE_MS > 0 &&
           RB_REAR_MOVE_MS < RB_REAR_MAX_MS && LB_SHAKE_DURATION_MS > 0 &&
           LB_SHAKE_HALF_PERIOD_MS > LB_SHAKE_BRAKE_MS && LB_SHAKE_BRAKE_MS >= TICK_MS &&
           LB_SHAKE_PWM > 0 && LB_SHAKE_PWM <= MAX_PWM &&
           LB_SHAKE_HALF_AMPLITUDE_ADC > LB_SHAKE_DEADBAND && LB_SHAKE_DEADBAND >= 0 &&
           SUPPORT_CAPTURE_DEADBAND > 0 && SUPPORT_CAPTURE_KP > 0.0f &&
           SUPPORT_CAPTURE_MIN_PWM > 0 && SUPPORT_CAPTURE_MIN_PWM <= SUPPORT_CAPTURE_MAX_PWM &&
           speedScale > 0.0f && isfinite(speedScale);
  }
  /** actionConfigurationValid：原阶段/轨迹步骤；主循环调用，有限执行。 */
  bool actionConfigurationValid() {
    bool ok = actionConfigChecks();
    if (!ok)
      printConfigRangeHints();
    return ok;
  }
  /** finishAction：结束清理并通知调度器；此处不执行复位。 */

};
