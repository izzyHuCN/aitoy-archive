/** GreetAction：打招呼动作；参数值和阶段公式从 复位最终+打招呼1最终(2).txt 迁移。
 * 执行：仅后腿RISE按ADC规定行程并保持同一目标；其他动作部分按各腿时间/PWM。
 * 时间：阶段轨迹按dt×本动作speedScale；墙钟停顿/保护按now差值，不能只凭_MS后缀判断。
 * 原SPAN/DELTA仅作固定计划参数；PWM=0..255。旧KP/捕获参数保留兼容；保持使用独立参数。
 * 空闲腿使用原双路255刹车；阶段只由时间推进，后腿保持不参与阶段等待。
 * 调参只修改本类参数；所有生命周期复位由ActionManager统一执行。
 */
#pragma once
#include "ActionSupport.h"
#include "RearPositionHold.h"
#include "../app/ActionPolicy.h"
class GreetAction final : public ActionSupport {
 public:
  explicit GreetAction(Hardware& hardware) : ActionSupport(hardware, true) {}

  const char* name() const override {
    return "打招呼";
  }
  ActionType type() const override {
    return ActionType::Greet;
  }
  uint8_t version() const override {
    return 1;
  }
  /** now=当前millis；公共复位已完成后进入轨迹，初始化本次缓存，无等待。 */
  void begin(uint32_t now) override {
    startLifecycle();
    for(auto& hold : rearHold) hold.reset();
    for(auto& reached : rearRiseReached) reached=false;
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
    Console.printf("GREET WAVE cycles=%.1f; cycle=%lu ms; motion=%.0f ms; last half headward, RF brake through finish\n",
                   double(WAVE_CYCLES),(unsigned long)waveCycleMs,double(waveDur));
    Console.printf("GREET rear travel ADC: LB=%d RB=%d; lift PWM=%d..%d/%d..%d; hold PWM=%d..%d/%d..%d; deadband %d/%d; fixed target, no stage wait\n",
                   RISE_REAR_TRAVEL_ADC[2],RISE_REAR_TRAVEL_ADC[3],
                   RISE_REAR_LIFT_MIN_PWM[2],RISE_REAR_LIFT_MAX_PWM[2],
                   RISE_REAR_LIFT_MIN_PWM[3],RISE_REAR_LIFT_MAX_PWM[3],
                   RISE_REAR_HOLD_MIN_PWM[2],RISE_REAR_HOLD_MAX_PWM[2],
                   RISE_REAR_HOLD_MIN_PWM[3],RISE_REAR_HOLD_MAX_PWM[3],
                   RISE_REAR_HOLD_INNER_ADC,RISE_REAR_HOLD_OUTER_ADC);
  }
  const char* phase() override { return cancelled ? "CANCELLED" : finished ? "DONE" : timedProgram.phase(); }
  /** 立即刹车并作废当前阶段；下一次begin从动作起点重新初始化，速度/调参保留。 */
  void cancel() override {
    ActionSupport::cancel();
    for(auto& hold : rearHold) hold.reset();
    for(auto& reached : rearRiseReached) reached=false;
    state = ST_MANUAL_BRAKE;
    stateStart = millis();
    stageMs = 0;
  }
  /** 合法返回true；起动及调速前校验，失败不驱动，保留原边界。 */
  bool validate() override {
    for(int i=2;i<4;++i) {
      if(RISE_REAR_TRAVEL_ADC[i]<0 || RISE_REAR_TRAVEL_ADC[i]>=ADC_PERIOD/2) return false;
      if(RISE_REAR_LIFT_MIN_PWM[i]<0 || RISE_REAR_LIFT_MIN_PWM[i]>RISE_REAR_LIFT_MAX_PWM[i] ||
         RISE_REAR_LIFT_MAX_PWM[i]>255) return false;
      if(RISE_REAR_HOLD_MIN_PWM[i]<0 || RISE_REAR_HOLD_MIN_PWM[i]>RISE_REAR_HOLD_MAX_PWM[i] ||
         RISE_REAR_HOLD_MAX_PWM[i]>255) return false;
    }
    if(RISE_REAR_HOLD_INNER_ADC<0 || RISE_REAR_HOLD_OUTER_ADC<=RISE_REAR_HOLD_INNER_ADC) return false;
    for(float rate : TIMED_NOMINAL_RATE) if(!isfinite(rate) || rate<=0) return false;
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
  RearPositionHold rearHold[2];
  bool rearRiseReached[2] = {};
  int riseStageIndex=0, holdEndStageIndex=0;
  // LF/RF/LB/RB. Actual ADC travel from each rear leg's RISE-entry position.
  // Old nominal (500-180)/5 = 64 counts; now distance, never a pulse duration.
  const int RISE_REAR_TRAVEL_ADC[4] = {0, 0, 600, 600};
  // LF/RF/LB/RB；这里只调后腿下标2/3（左后/右后），PWM范围0..255。
  // 抬升力度：仅RISE阶段尚未首次到位的腿使用；与保持力度完全分开。
  const int RISE_REAR_LIFT_MIN_PWM[4] = {0, 0, 200, 200};
  const int RISE_REAR_LIFT_MAX_PWM[4] = {0, 0, 220, 220};
  // 保持/拉回力度：本腿首次到位后，或RISE按时结束后使用。
  // PWM是纠偏范围，到位仍刹车，不会持续按最大PWM顶住。
  const int RISE_REAR_HOLD_MIN_PWM[4] = {0, 0, 160, 160};
  const int RISE_REAR_HOLD_MAX_PWM[4] = {0, 0, 210, 210};
  const int RISE_REAR_HOLD_INNER_ADC = 4;
  const int RISE_REAR_HOLD_OUTER_ADC = 12;
  // Initial time conversion estimate from the original 4500 ADC/s roll reference.
  // These four independent constants need mechanical calibration for exact angles.
  const float TIMED_NOMINAL_RATE[4] = {4500,4500,4500,4500};
  float pulseTime(int i, float span, int minimum, int maximum) const {
    const float mean = 0.5f*float(minimum+maximum)/255.0f;
    return span <= 0 || mean <= 0 ? 0 : 1000.0f*span/(TIMED_NOMINAL_RATE[i]*mean);
  }
  void configureTimedProgram() {
    timedProgram.clear();

    rebuildTiming();
    auto& sit=timedProgram.add("SIT",sitDur);
    for(int i=2;i<4;++i) sit.pulse(i,HEAD_SIGN[i],sitDur,SIT_MIN_PWM,SIT_MAX_PWM,0,false,SIT_RAMP_MS);
    timedProgram.add("PAUSE1",0,SIT_PAUSE_MS);
    riseStageIndex=timedProgram.count;
    auto& rise=timedProgram.add("RISE",riseDur);
    for(int i=2;i<4;++i) {
      const float delta=float(riseForward+riseTrim[i]-sitSpan);
      // Direction only. Rear output is the ADC controller for the full timed
      // stage, then the SAME target is held; arrival never advances the stage.
      rise.pulse(i,HEAD_SIGN[i]*(delta>=0?1:-1),riseDur,
                 RISE_MIN_PWM,RISE_MAX_PWM,0,false,20.0f);
    }
    timedProgram.add("RISE-SETTLE",0,RISE_SETTLE_MS);
    auto& prep=timedProgram.add("WAVE-PREP",WAVE_TRANSITION_MS);
    prep.pulse(1,HEAD_SIGN[1],pulseTime(1,fabsf(waveBackOffset()),MIN_PWM,255),MIN_PWM,255,0,false,10);
    auto& wave=timedProgram.add("WAVE",waveDur);
    const int wavePWM=constrain(int(lroundf(255*3.14159265f*(waveFrontOffset()-waveBackOffset())*1000/(float(waveCycleMs)*TIMED_NOMINAL_RATE[1]))),MIN_PWM,255);
    wave.oscillate(1,HEAD_SIGN[1],waveDur,float(waveCycleMs),MIN_PWM,wavePWM);
    // The last half-cycle already ends headward. Keep its endpoint with
    // the original brake; do not issue the old outward return pulse.
    timedProgram.add("WAVE-RETURN",WAVE_TRANSITION_MS);
    timedProgram.add("PAUSE2",0,RISE_PAUSE_MS);
    holdEndStageIndex=timedProgram.count;
    auto& sweep=timedProgram.add("SWEEP",0,SWEEP_MAX_MS);
    for(int i=2;i<4;++i) sweep.pulse(i,HEAD_SIGN[i],pulseTime(i,4096.0f-float(riseForward+riseTrim[i]),SWEEP_MIN_PWM,SWEEP_MAX_PWM),SWEEP_MIN_PWM,SWEEP_MAX_PWM,0,true,20);
    // LF keeps its original step; RF brakes at the final headward endpoint
    // until the unchanged common after-action reset starts.
    for(int i=0;i<1;++i) {
      sweep.oscillate(i,HEAD_SIGN[i],float(SWEEP_MAX_MS),float(SWEEP_MAX_MS),HOLD_LOCK_MIN_PWM,constrain(int(lroundf(255*3.14159265f*FRONT_RESET_FORWARD_SPAN*1000/(0.4f*float(SWEEP_MAX_MS)*TIMED_NOMINAL_RATE[i]))),HOLD_LOCK_MIN_PWM,HOLD_LOCK_MAX_PWM),TimedLegProgram::FrontStep,true);
    }
  }

  int timedLegCommand(TimedLegProgram& program, int i, uint32_t now,
                       float wall, float speed) override {
    const auto& leg=program.stages[program.index].legs[i];
    const bool holdStage=program.index>=riseStageIndex && program.index<holdEndStageIndex;
    if(i<2 || !holdStage)
      return leg.command(wall,program.motionElapsed,speed);
    const bool fresh=adcFilterReady[i] && adcCandidateAcceptedThisTick[i] &&
                     !adcLargeJumpRejectedThisTick[i] && !adcRecoveryPending[i];
    auto& hold=rearHold[i-2];
    if(!hold.captured) {
      // Only establish a start/target during RISE. Missing the entire RISE
      // must not unexpectedly start a new rise during the later wave.
      if(!fresh || program.index!=riseStageIndex) return 0;
      hold.setTarget(adc[i]+legTimeRiseDirection(i)*RISE_REAR_TRAVEL_ADC[i],now);
    }
    // Each rear leg switches once on its own arrival/crossing. Never recapture
    // the target or return to lift power when it later sags or overshoots.
    const int error=circularSignedDelta(hold.targetADC,adc[i]);
    if(fresh && program.index==riseStageIndex &&
       (std::abs(error)<=RISE_REAR_HOLD_INNER_ADC || error*legTimeRiseDirection(i)<=0))
      rearRiseReached[i-2]=true;
    const bool lifting=program.index==riseStageIndex && !rearRiseReached[i-2];
    RearPositionHold::Config c;
    c.minimumPWM=lifting ? RISE_REAR_LIFT_MIN_PWM[i] : RISE_REAR_HOLD_MIN_PWM[i];
    c.maximumPWM=lifting ? RISE_REAR_LIFT_MAX_PWM[i] : RISE_REAR_HOLD_MAX_PWM[i];
    c.innerADC=RISE_REAR_HOLD_INNER_ADC; c.outerADC=RISE_REAR_HOLD_OUTER_ADC;
    // Preserve filter/ramp state and the fixed target across the power change.
    return hold.command(adc[i],fresh,now,c);
  }

  int legTimeRiseDirection(int i) const {
    const int delta=riseForward+riseTrim[i]-sitSpan;
    return HEAD_SIGN[i]*(delta>=0?1:-1);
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
  enum GStage {
    G_SIT,
    G_PAUSE,
    G_RISE,
    G_RISE_SETTLE,
    G_WAVE_PREP,
    G_WAVE,
    G_WAVE_RETURN,
    G_SWEEP_OUT,
    G_DONE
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
  const float KP_TRACK = 0.9f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int MIN_PWM = 100;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int MOVE_DEADBAND = 10;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HOLD_DEADBAND = 20;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int LOCK_DEADBAND = 6;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float LOCK_KP = 2.5f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int LOCK_MIN_PWM = 100;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int LOCK_MAX_PWM = 210;
  // 毫秒参数；本段墙钟或轨迹用途见调用处及时间词典，不能统一除以speedScale；调大延长对应段。
  const uint32_t ACTION_RUN_MS = 0;
  // 本动作独立速度倍率；默认见右侧，调大缩短轨迹时间，墙钟超时/停顿不自动缩短；范围见validate。
  float speedScale = 1.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  int sitSpan = 500;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const int SIT_SPAN_MAX = 700;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float SIT_SPEED = 3200.0f;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float SIT_KP = 1.3f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int SIT_MIN_PWM = 200;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int SIT_MAX_PWM = 255;
  // 阶段时间轴毫秒；按dt×speedScale推进，倍率大实际时间短；调大延长本段，范围见validate。
  const uint32_t SIT_RAMP_MS = 120;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int SIT_DONE_DEADBAND = 30;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t SIT_MAX_MS = 1500;
  // 毫秒参数；本段墙钟或轨迹用途见调用处及时间词典，不能统一除以speedScale；调大延长对应段。
  const uint32_t SIT_PAUSE_MS = 500;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  int riseForward = 180;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int RISE_FORWARD_MAX = 700;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float RISE_SPEED = 900.0f;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float RISE_KP = 1.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int RISE_MIN_PWM = 250;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int RISE_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int RISE_DONE_DEADBAND = 99;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t RISE_MAX_MS = 3000;
  // 毫秒参数；本段墙钟或轨迹用途见调用处及时间词典，不能统一除以speedScale；调大延长对应段。
  const uint32_t RISE_PAUSE_MS = 500;
  // 阶段时间轴毫秒；按dt×speedScale推进，倍率大实际时间短；调大延长本段，范围见validate。
  uint32_t waveCycleMs = 800;
  // 5个完整往复+最后朝头半周期，共11次单向摆动；允许半周期。
  // 单周期800ms，默认WAVE共4400ms；实际墙钟按speedScale缩放。
  const float WAVE_CYCLES = 5.5f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  int waveExtra = 300;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  int waveFrontExtra = 300;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  int waveBackForward = 50;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t WAVE_MAX_MS = 40000;
  // 阶段时间轴毫秒；按dt×speedScale推进，倍率大实际时间短；调大延长本段，范围见validate。
  const uint32_t WAVE_TRANSITION_MS = 250;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t WAVE_TRANSITION_MAX_MS = 900;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int WAVE_TRANSITION_DEADBAND = 20;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t SWEEP_MAX_MS = 2000;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float SWEEP_KP = 1.35f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int SWEEP_MIN_PWM = 220;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int SWEEP_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int SWEEP_DONE_DEADBAND = 60;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const int FRONT_RESET_FORWARD_SPAN = 350;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HOLD_LOCK_DEADBAND = 10;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float HOLD_LOCK_KP = 1.8f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int HOLD_LOCK_MIN_PWM = 60;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int HOLD_LOCK_MAX_PWM = 200;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float REAR_HOLD_KP = 3.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int REAR_HOLD_MIN_PWM = 90;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int REAR_HOLD_MAX_PWM = 210;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int REAR_HOLD_DEADBAND = 5;
  // 12位ADC目标软限位0..4095；仅校验，不改变原驱动公式，不受speedScale影响。
  const int SOFT_ADC_MIN = 60;
  // 12位ADC目标软限位0..4095；仅校验，不改变原驱动公式，不受speedScale影响。
  const int SOFT_ADC_MAX = 4035;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t STALL_WINDOW_MS = 220;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int STALL_MOVE_MIN = 12;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int STALL_CHECK_PWM = 200;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int SYNC_PWM_GAP = 60;
  // 数学圆周率，弧度；固定常量，不用于调参。
  const float PI_F = 3.14159265f;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  GStage gStage = G_DONE;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t stageWallStart = 0;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float stageMs = 0.0f;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  float sitDur = 0.0f;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  float riseDur = 0.0f;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  float waveDur = 0.0f;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  float waveSpan = 0.0f;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  int sitStart[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  int riseStart[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t stallT0[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  int stallAdc[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool stallFlag[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  GStage pauseNext = G_DONE;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  uint32_t pauseDuration = 0;
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  float pauseHoldLB = 0.0f;
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  float pauseHoldRB = 0.0f;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float waveTransitionStart = 0.0f;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long sweepADC[4] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  int sweepPrevADC[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  long sweepStart[4] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long sweepGoal[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  long sweepTravel[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool sweepLocked[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool sweepUnwrapReady = false;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool riseStallWarned = false;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool riseSettleActive[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool rearHoldActive[4] = {};
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t RISE_SETTLE_MS = 800;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int RISE_SETTLE_DB = 3;
  // 原动作参数，默认见声明；合法范围由validate约束，调参前核对使用它的轨迹/保护函数。
  const int RISE_SETTLE_DB_OFF = 2;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float RISE_SETTLE_KP = 2.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int RISE_SETTLE_MIN_PWM = 60;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int RISE_SETTLE_MAX_PWM = 180;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  int riseTrim[4] = {0, 0, 0, 0};
  ResetState state = ST_CENTER_HOLD;
  uint32_t stateStart = 0;
  /** rebuildTiming：原阶段/轨迹步骤；主循环调用，有限执行。 */
  void rebuildTiming() {
    sitDur = 1000.0f * (float)sitSpan / SIT_SPEED;
    riseDur = 1000.0f * (float)sitSpan / RISE_SPEED;
    waveSpan = (float)(sitSpan + waveExtra);
    waveDur = (float)(WAVE_CYCLES * waveCycleMs);
  }
  /** riseTargetAdc：原阶段/轨迹步骤；主循环调用，有限执行。 */
  float riseTargetAdc(int i) {
    return (float)CENTER[i] + HEAD_SIGN[i] * ((float)riseForward + (float)riseTrim[i]);
  }
  /** waveFrontOffset：原阶段/轨迹步骤；主循环调用，有限执行。 */
  float waveFrontOffset() {
    return waveSpan + (float)waveFrontExtra;
  }
  /** waveBackOffset：原阶段/轨迹步骤；主循环调用，有限执行。 */
  float waveBackOffset() {
    return fminf((float)waveBackForward, waveFrontOffset() - 1.0f);
  }
  /** finishAction：结束清理并通知调度器；此处不执行复位。 */

  /** printConfigRangeHints：原阶段/轨迹步骤；主循环调用，有限执行。 */
  void printConfigRangeHints() {
    Console.println("CONFIG FAIL: 有参数超出允许范围（括号内是允许区间，逐项对照）：");
    Console.printf("  sitSpan=%d (200~%d)   riseForward=%d (0~%d)\n", sitSpan, SIT_SPAN_MAX,
                   riseForward, RISE_FORWARD_MAX);
    Console.printf(
        "  waveExtra=%d (0~300)  waveFrontExtra=%d (0~300)  waveBackForward=%d (0~300)\n",
        waveExtra, waveFrontExtra, waveBackForward);
    Console.printf("  waveCycleMs=%lu (200~3000)\n", (unsigned long)waveCycleMs);
    Console.printf("  后腿坐姿目标 LB=%d RB=%d（必须在 SOFT_ADC_MIN..MAX=%d..%d 内）\n",
                   CENTER[2] + HEAD_SIGN[2] * sitSpan, CENTER[3] + HEAD_SIGN[3] * sitSpan,
                   SOFT_ADC_MIN, SOFT_ADC_MAX);
    Console.printf("  招手前/后限位(相对中位前移)=%d / %d（后限位必须小于前限位）\n",
                   sitSpan + waveExtra + waveFrontExtra, waveBackForward);
    Console.printf("  撑起目标 LB=%d RB=%d  堵转/软限位/速度/时长相关见上方参数区\n",
                   CENTER[2] + HEAD_SIGN[2] * riseForward, CENTER[3] + HEAD_SIGN[3] * riseForward);
  }
  /** actionConfigChecks：原阶段/轨迹步骤；主循环调用，有限执行。 */
  bool actionConfigChecks() {
    rebuildTiming();
    for (int i = 0; i < 4; i++) {
      if (HEAD_SIGN[i] != 1 && HEAD_SIGN[i] != -1)
        return false;
      if (CENTER[i] < SOFT_ADC_MIN + 60 || CENTER[i] > SOFT_ADC_MAX - 60)
        return false;
    }
    if (sitSpan < 200 || sitSpan > SIT_SPAN_MAX)
      return false;
    if (CENTER[2] + HEAD_SIGN[2] * sitSpan < SOFT_ADC_MIN ||
        CENTER[2] + HEAD_SIGN[2] * sitSpan > SOFT_ADC_MAX)
      return false;
    if (CENTER[3] + HEAD_SIGN[3] * sitSpan < SOFT_ADC_MIN ||
        CENTER[3] + HEAD_SIGN[3] * sitSpan > SOFT_ADC_MAX)
      return false;
    if (waveExtra < 0 || waveExtra > 300)
      return false;
    if (waveFrontExtra < 0 || waveFrontExtra > 300)
      return false;
    if (waveBackForward < 0 || waveBackForward > 300)
      return false;
    int baseWaveFwd = sitSpan + waveExtra;
    int waveFrontFwd = baseWaveFwd + waveFrontExtra;
    int waveBackFwd = waveBackForward;
    if (waveBackFwd >= waveFrontFwd)
      return false;
    if (CENTER[1] + HEAD_SIGN[1] * waveFrontFwd < SOFT_ADC_MIN ||
        CENTER[1] + HEAD_SIGN[1] * waveFrontFwd > SOFT_ADC_MAX)
      return false;
    if (CENTER[1] + HEAD_SIGN[1] * waveBackFwd < SOFT_ADC_MIN ||
        CENTER[1] + HEAD_SIGN[1] * waveBackFwd > SOFT_ADC_MAX)
      return false;
    if (waveCycleMs < 200 || waveCycleMs > 3000)
      return false;
    if (riseForward < 0 || riseForward > RISE_FORWARD_MAX)
      return false;
    if (CENTER[2] + HEAD_SIGN[2] * riseForward < SOFT_ADC_MIN ||
        CENTER[2] + HEAD_SIGN[2] * riseForward > SOFT_ADC_MAX)
      return false;
    if (CENTER[3] + HEAD_SIGN[3] * riseForward < SOFT_ADC_MIN ||
        CENTER[3] + HEAD_SIGN[3] * riseForward > SOFT_ADC_MAX)
      return false;
    for (int i = 2; i <= 3; i++) {
      float goal = riseTargetAdc(i);
      if (goal < SOFT_ADC_MIN || goal > SOFT_ADC_MAX)
        return false;
    }
    if (FRONT_RESET_FORWARD_SPAN < 0)
      return false;
    if (SWEEP_MAX_MS == 0 || SWEEP_KP <= 0.0f)
      return false;
    if (SWEEP_MIN_PWM <= 0 || SWEEP_MIN_PWM > SWEEP_MAX_PWM || SWEEP_MAX_PWM > MAX_PWM ||
        SWEEP_DONE_DEADBAND < 0)
      return false;
    if (WAVE_TRANSITION_MS == 0 || WAVE_TRANSITION_MAX_MS < WAVE_TRANSITION_MS ||
        WAVE_TRANSITION_DEADBAND < 0)
      return false;
    if (!(SIT_SPEED > 0.0f) || !(RISE_SPEED > 0.0f))
      return false;
    if (!(sitDur > 0.0f) || !(riseDur > 0.0f) || !(waveDur > 0.0f))
      return false;
    if (!isfinite(speedScale) || speedScale <= 0.0f)
      return false;
    if (SOFT_ADC_MIN < 0 || SOFT_ADC_MAX >= ADC_PERIOD || SOFT_ADC_MIN >= SOFT_ADC_MAX)
      return false;
    if (SIT_DONE_DEADBAND < 0 || RISE_DONE_DEADBAND < 0)
      return false;
    if (STALL_MOVE_MIN < 0 || STALL_CHECK_PWM < 0 || SYNC_PWM_GAP < 0)
      return false;
    if (HOLD_LOCK_MIN_PWM <= 0 || HOLD_LOCK_MIN_PWM > HOLD_LOCK_MAX_PWM ||
        HOLD_LOCK_MAX_PWM > MAX_PWM)
      return false;
    if (REAR_HOLD_MIN_PWM <= 0 || REAR_HOLD_MIN_PWM > REAR_HOLD_MAX_PWM ||
        REAR_HOLD_MAX_PWM > MAX_PWM)
      return false;
    if (HOLD_LOCK_DEADBAND < 0 || REAR_HOLD_DEADBAND < 0)
      return false;
    return MIN_PWM > 0 && MIN_PWM <= MAX_PWM && MOVE_DEADBAND >= 0 && HOLD_DEADBAND >= 0 &&
           KP_TRACK > 0.0f;
  }
  /** actionConfigurationValid：原阶段/轨迹步骤；主循环调用，有限执行。 */
  bool actionConfigurationValid() {
    bool ok = actionConfigChecks();
    if (!ok)
      printConfigRangeHints();
    return ok;
  }
};
