// 当前左翻滚的完整左右镜像；由 tools/mirror_right_roll.py 生成。
/** RightBeforeSecondPush：右翻滚动作；参数值和阶段公式从 复位最终+右翻滚最终(2).txt 迁移。
 * 执行：前两阶段定时；第三阶段两蹬伸腿ADC全力到顶，锁存刹车保持后回拉。
 * 时间：阶段轨迹按dt×本动作speedScale；墙钟停顿/保护按now差值，不能只凭_MS后缀判断。
 * PUSH-A两腿独立255蹬伸，到顶立即锁存；均锁存后刹车保持600ms，再执行原回拉。
 * 未到目标或回拉超时即静默刹车、结束本次动作，由调度器归中，不再执行后续翻滚段。
 * 最高点指本腿设定ADC蹬伸终点；不测机身高度。归中由原ResetService负责。
 * 调参只修改本类参数；所有生命周期复位由ActionManager统一执行。
 */
#pragma once
#include "../../src/actions/ActionSupport.h"
#include "../../src/app/ActionPolicy.h"
class RightBeforeSecondPush final : public ActionSupport {
 public:
  explicit RightBeforeSecondPush(Hardware& hardware) : ActionSupport(hardware, true) {}

  const char* name() const override {
    return "右翻滚";
  }
  ActionType type() const override {
    return ActionType::RollRight;
  }
  uint8_t version() const override {
    return 1;
  }
  /** now=当前millis；公共复位已完成后进入轨迹，初始化本次缓存，无等待。 */
  void begin(uint32_t now) override {
    startLifecycle();
    resetPushTravel();
    configureTimedProgram();
    timedProgram.begin(now);
    outputTimedProgram(timedProgram,now,speedScale);
  }
  /** PUSH-A两腿到顶锁存并定时刹车保持后回拉；双腿回拉完成才进入原收尾。 */
  void update(uint32_t now, uint32_t dt) override {
    if (finished) return;
    if(timedProgram.index==2 && !timedProgram.holding && STAGE3_ON) {
      outputTimedProgram(timedProgram,now,speedScale);
      if(pushTimeout) { markFinished(); return; }
      if(pushTravel[LEG_LF].reached && pushTravel[LEG_RB].reached && !pushTravel[LEG_LF].returning) {
        // 到顶标志锁存，不因ADC偏移或掉采样重新驱动，也不重计保持时间。
        if(!peakHoldTiming) { peakHoldTiming=true; peakHoldStart=now; }
        if(peakHoldTiming && uint32_t(now-peakHoldStart)>=ROLL3_HOLD_MS) {
          for(int i:{LEG_LF,LEG_RB}) { pushTravel[i].returning=true; pushTravel[i].returnStart=now; }
          Console.printf("%s PUSH-A both peaks brake-latched %lu ms; return\n",name(),(unsigned long)ROLL3_HOLD_MS);
          outputTimedProgram(timedProgram,now,speedScale);
          if(pushTimeout) { markFinished(); return; }
        }
      }
      if(pushTravel[LEG_LF].done && pushTravel[LEG_RB].done) {
        ++timedProgram.index;
        timedProgram.wallStart=now;
        timedProgram.motionElapsed=0;
        outputTimedProgram(timedProgram,now,speedScale);
      }
    } else updateTimedProgram(timedProgram,now,dt,speedScale);
  }
  /** 输出本动作实际参数/时间计划，不改变PWM，日志缓存可丢弃。 */
  void printParameters() override {
    if(timedProgram.count==0) configureTimedProgram();
    printTimedProgram(timedProgram);
    Console.printf("PUSH-A ADC kick/return PWM=255; peak hold=BRAKE LATCH, no position PWM; LF/RB push=%ld/%ld return=%ld/%ld\n",
                   ROLL3_PUSH_DELTA_LF,ROLL3_PUSH_DELTA_RB,ROLL3_RETURN_DELTA_LF,ROLL3_RETURN_DELTA_RB);
    Console.printf("PUSH-A kick limit=%lu ms; both peaks latched brake hold=%lu ms; return limit=%lu ms\n",
                   (unsigned long)ROLL3_PUSH_MAX_MS,(unsigned long)ROLL3_HOLD_MS,
                   (unsigned long)ROLL3_RETRACT_MAX_MS);
  }
  const char* phase() override { return cancelled ? "CANCELLED" : finished ? "DONE" : timedProgram.phase(); }
  bool isTestHold() const override { return timedProgram.holding; }
  /** 立即刹车并作废当前阶段；下一次begin从动作起点重新初始化，速度/调参保留。 */
  void cancel() override {
    ActionSupport::cancel();
    resetPushTravel();
    state = ST_MANUAL_BRAKE;
    stateStart = millis();
    testHold = false;
    rollStableTiming = false;
    roll2HoldStarted = false;
    rollStageMs = 0;
  }
  /** 合法返回true；起动及调速前校验，失败不驱动，保留原边界。 */
  bool validate() override {
    for(float rate : TIMED_NOMINAL_RATE) if(!isfinite(rate) || rate<=0) return false;
    if(ROLL3_DEADBAND>=ROLL3_PUSH_DELTA_LF || ROLL3_DEADBAND>=ROLL3_PUSH_DELTA_RB ||
       ROLL3_DEADBAND>=-ROLL3_RETURN_DELTA_LF || ROLL3_DEADBAND>=-ROLL3_RETURN_DELTA_RB ||
       ROLL3_PUSH_DIR_LF!=-ROLL3_RETURN_DIR_LF || ROLL3_PUSH_DIR_RB!=-ROLL3_RETURN_DIR_RB ||
       ROLL3_PUSH_MAX_MS==0 || ROLL3_PUSH_MAX_MS>10000 || ROLL3_RETURN_MAX_MS==0 ||
       ROLL3_RETRACT_MAX_MS==0 || ROLL3_RETRACT_MAX_MS>4000) return false;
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
  struct PushTravel {
    bool captured=false, reached=false, returning=false, done=false;
    int previousADC=0, direction=0;
    long position=0, peak=0, returnTarget=0;
    uint32_t returnStart=0;
  };
  PushTravel pushTravel[4];
  bool peakHoldTiming=false;
  uint32_t peakHoldStart=0;
  bool pushTimeout=false;
  void resetPushTravel() {
    for(auto& move:pushTravel) move=PushTravel{};
    peakHoldTiming=false; peakHoldStart=0; pushTimeout=false;
  }
  bool freshPushADC(int i) const {
    return adcFilterReady[i] && adcCandidateAcceptedThisTick[i] && !adcLargeJumpRejectedThisTick[i] && !adcRecoveryPending[i];
  }
  int stopForPushTimeout() {
    // 到位超时仅标记本次动作结束；update统一刹车并交给原AfterAction归中，不输出告警。
    pushTimeout=true;
    return 0;
  }
  int timedLegCommand(TimedLegProgram& program,int i,uint32_t now,
                      float wall,float speed) override {
    if(pushTimeout) return 0;
    const auto& leg=program.stages[program.index].legs[i];
    if(program.index!=2 || (i!=LEG_LF && i!=LEG_RB))
      return leg.command(wall,program.motionElapsed,speed);
    auto& move=pushTravel[i];
    if(move.done) return 0;
    const bool fresh=freshPushADC(i);
    if(!fresh) {
      if(!move.reached && wall>=leg.delay+ROLL3_PUSH_MAX_MS) return stopForPushTimeout();
      if(move.returning && uint32_t(now-move.returnStart)>=ROLL3_RETRACT_MAX_MS) return stopForPushTimeout();
      return 0;
    }
    if(!move.captured) {
      move.captured=true; move.previousADC=adc[i]; move.position=adc[i];
      move.direction=leg.direction;
      const long pushSpan=i==LEG_LF ? ROLL3_PUSH_DELTA_LF : ROLL3_PUSH_DELTA_RB;
      const long returnSpan=-(i==LEG_LF ? ROLL3_RETURN_DELTA_LF : ROLL3_RETURN_DELTA_RB);
      move.peak=move.position+move.direction*pushSpan;
      // Anchor return to the planned peak, not an overshot measurement.
      move.returnTarget=move.peak-move.direction*returnSpan;
    } else {
      move.position+=circularSignedDelta(adc[i],move.previousADC);
      move.previousADC=adc[i];
    }
    if(wall<leg.delay) return 0;
    if(!move.reached && (move.peak-move.position)*move.direction<=ROLL3_DEADBAND) move.reached=true;
    if(!move.reached && wall>=leg.delay+ROLL3_PUSH_MAX_MS) return stopForPushTimeout();
    if(move.returning) {
      goalADC[i]=normalizeADC(int(move.returnTarget));
      if((move.position-move.returnTarget)*move.direction<=ROLL3_DEADBAND) {
        move.done=true; return 0;
      }
      if(uint32_t(now-move.returnStart)>=ROLL3_RETRACT_MAX_MS) return stopForPushTimeout();
      return -move.direction*MAX_PWM;
    }
    goalADC[i]=normalizeADC(int(move.peak));
    // 到顶后永久锁存到本次回拉开始；0命令由原驱动转换为双路刹车。
    if(move.reached) return 0;
    return move.direction*MAX_PWM;
  }
  // Initial time conversion estimate from the original 4500 ADC/s roll reference.
  // These four independent constants need mechanical calibration for exact angles.
  const float TIMED_NOMINAL_RATE[4] = {4500,4500,4500,4500};
  float pulseTime(int i, float span, int minimum, int maximum) const {
    const float mean = 0.5f*float(minimum+maximum)/255.0f;
    return span <= 0 || mean <= 0 ? 0 : 1000.0f*span/(TIMED_NOMINAL_RATE[i]*mean);
  }
  void configureTimedProgram() {
    timedProgram.clear();

    auto& tip=timedProgram.add("TIP",0,ROLL1_MAX_MS,STAGE1_ON);
    const float spans[4]={ROLL1_SPAN_RF,ROLL1_SPAN_LF,ROLL1_SPAN_RB,ROLL1_SPAN_LB};
    // Assign by physical roles so the generator can mirror the whole action.
    const int roles[4]={LEG_RF,LEG_LF,LEG_RB,LEG_LB};
    for(int k=0;k<4;++k) {
      const int i=roles[k]; const float delay=i==LEG_LF?float(ROLL1_LF_DELAY_MS):0;
      if(spans[k]>ROLL1_DEADBAND)
        tip.pulse(i,HEAD_SIGN[i]*ROLL1_DIR[i],pulseTime(i,spans[k],ROLL1_MIN_PWM,ROLL1_MAX_PWM),ROLL1_MIN_PWM,ROLL1_MAX_PWM,delay,true,10,true);
    }
    auto& inertia=timedProgram.add("INERTIA",0,ROLL2_MAX_MS,STAGE2_ON);
    inertia.pulse(LEG_RF,-HEAD_SIGN[LEG_RF],std::min(float(ROLL2_MAX_MS-ROLL2_HOLD_MS),pulseTime(LEG_RF,ROLL1_SPAN_RF+ROLL2_REAR_SPAN_RF,ROLL2_MIN_PWM,ROLL2_MAX_PWM)),ROLL2_MIN_PWM,ROLL2_MAX_PWM,0,true,15,true);
    inertia.pulse(LEG_LB,-HEAD_SIGN[LEG_LB],std::min(float(ROLL2_MAX_MS-ROLL2_HOLD_MS),pulseTime(LEG_LB,fabsf(ROLL2_REAR_SPAN_LB-ROLL1_SPAN_LB),ROLL2_MIN_PWM,ROLL2_MAX_PWM)),ROLL2_MIN_PWM,ROLL2_MAX_PWM,0,true,15,true);
    auto& push=timedProgram.add("PUSH-A",0,ROLL3_PUSH_MAX_MS+ROLL3_RB_DELAY_MS+ROLL3_HOLD_MS+ROLL3_RETRACT_MAX_MS,STAGE3_ON);
    push.pulse(LEG_LF,HEAD_SIGN[LEG_LF]*ROLL3_PUSH_DIR_LF,ROLL3_PUSH_MAX_MS,MAX_PWM,MAX_PWM,0,true);
    push.pulse(LEG_RB,HEAD_SIGN[LEG_RB]*ROLL3_PUSH_DIR_RB,ROLL3_PUSH_MAX_MS,MAX_PWM,MAX_PWM,ROLL3_RB_DELAY_MS,true);
    auto& hold=timedProgram.add("PUSH-B",0,ROLL3_HOLD_MAX_MS);
    hold.pulse(LEG_RF,HEAD_SIGN[LEG_RF],pulseTime(LEG_RF,ROLL2_REAR_SPAN_RF,ROLL3_MIN_PWM,ROLL3_MAX_PWM),ROLL3_MIN_PWM,ROLL3_MAX_PWM,ROLL3_RF_DELAY_MS,true);
    auto& back=timedProgram.add("PUSH-C",0,ROLL3_RETURN_MAX_MS);
    back.pulse(LEG_LB,HEAD_SIGN[LEG_LB],pulseTime(LEG_LB,ROLL2_REAR_SPAN_LB,ROLL3_MIN_PWM,ROLL3_MAX_PWM),ROLL3_MIN_PWM,ROLL3_MAX_PWM,ROLL3_LB_DELAY_MS,true);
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
  const float LOCK_KP = 2.5f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int LOCK_MIN_PWM = 100;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int LOCK_MAX_PWM = 210;
  // 毫秒参数；本段墙钟或轨迹用途见调用处及时间词典，不能统一除以speedScale；调大延长对应段。
  const uint32_t ACTION_RUN_MS = 0;
  // 本动作独立速度倍率；默认见右侧，调大缩短轨迹时间，墙钟超时/停顿不自动缩短；范围见validate。
  float speedScale = 1.0f;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int LEG_RF = 1;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int LEG_LF = 0;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int LEG_RB = 3;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int LEG_LB = 2;
  // 身体朝向符号±1，用HEAD_SIGN换算到ADC方向；不可当成电气极性。
  const int BODY_HEAD = +1;
  // 身体朝向符号±1，用HEAD_SIGN换算到ADC方向；不可当成电气极性。
  const int BODY_TAIL = -1;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float ROLL1_SPAN_RF = 150.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float ROLL1_SPAN_LF = 1080.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float ROLL1_SPAN_RB = 1080.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float ROLL1_SPAN_LB = 10.0f;
  // 原动作参数，默认见声明；合法范围由validate约束，调参前核对使用它的轨迹/保护函数。
  const int ROLL1_DIR[4] = {BODY_HEAD, BODY_HEAD, BODY_TAIL, BODY_TAIL};
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float ROLL1_KP = 1.4f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int ROLL1_MIN_PWM = 200, ROLL1_MAX_PWM = 230;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int ROLL1_DEADBAND = 25;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int ROLL1_DONE_DEADBAND = 80;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  const uint32_t ROLL1_LF_DELAY_MS = 100;
  // 阶段时间轴毫秒；按dt×speedScale推进，倍率大实际时间短；调大延长本段，范围见validate。
  const uint32_t ROLL1_STABLE_MS = 100;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t ROLL1_MAX_MS = 1000;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float ROLL2_REAR_SPAN_RF = 1000.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float ROLL2_REAR_SPAN_LB = 800.0f;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float ROLL2_KP = 1.2f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int ROLL2_MIN_PWM = 200, ROLL2_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int ROLL2_DEADBAND = 35;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int ROLL2_DONE_DEADBAND = 45;
  // 阶段时间轴毫秒；按dt×speedScale推进，倍率大实际时间短；调大延长本段，范围见validate。
  const uint32_t ROLL2_STABLE_MS = 100;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  uint32_t ROLL2_HOLD_MS = 400;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t ROLL2_MAX_MS = 600;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  long ROLL3_PUSH_DELTA_LF = +1105;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  long ROLL3_PUSH_DELTA_RB = +400;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  long ROLL3_RETURN_DELTA_LF = -1350;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  long ROLL3_RETURN_DELTA_RB = -1600;
  // 原动作参数，默认见声明；合法范围由validate约束，调参前核对使用它的轨迹/保护函数。
  const int ROLL3_PUSH_DIR_LF = BODY_HEAD;
  // 原动作参数，默认见声明；合法范围由validate约束，调参前核对使用它的轨迹/保护函数。
  const int ROLL3_PUSH_DIR_RB = BODY_TAIL;
  // 原动作参数，默认见声明；合法范围由validate约束，调参前核对使用它的轨迹/保护函数。
  const int ROLL3_RETURN_DIR_LF = BODY_TAIL;
  // 原动作参数，默认见声明；合法范围由validate约束，调参前核对使用它的轨迹/保护函数。
  const int ROLL3_RETURN_DIR_RB = BODY_HEAD;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float ROLL3_KP = 1.35f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int ROLL3_MIN_PWM = 255, ROLL3_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int ROLL3_DEADBAND = 60;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int ROLL3_DONE_DEADBAND = 120;
  // 阶段时间轴毫秒；按dt×speedScale推进，倍率大实际时间短；调大延长本段，范围见validate。
  const uint32_t ROLL3_STABLE_MS = 100;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  const uint32_t ROLL3_RB_DELAY_MS = 80;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  const uint32_t ROLL3_RF_DELAY_MS = 70;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  const uint32_t ROLL3_LB_DELAY_MS = 70;
  // 毫秒参数；本段墙钟或轨迹用途见调用处及时间词典，不能统一除以speedScale；调大延长对应段。
  uint32_t ROLL3_HOLD_MS = 600;
  // 保护/告警墙钟毫秒；不随speedScale变；到时处理按原函数（继续/告警/刹车）保留。
  const uint32_t ROLL3_PUSH_MAX_MS = 4000;
  // 保护/告警墙钟毫秒；不随speedScale变；到时处理按原函数（继续/告警/刹车）保留。
  const uint32_t ROLL3_HOLD_MAX_MS = 1500;
  // 保护/告警墙钟毫秒；不随speedScale变；到时处理按原函数（继续/告警/刹车）保留。
  const uint32_t ROLL3_RETURN_MAX_MS = 1000;
  // PUSH-A两条支撑腿的ADC回拉保护上限；独立于原PUSH-C的1000ms收尾，到位立即停。
  const uint32_t ROLL3_RETRACT_MAX_MS = 2000;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const float MAX_SPAN_ADC = 4000.0f;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t ROLL_TOTAL_MAX_MS = 10000;
  // 分阶段实验开关；false会停在测试保持，必须取消后重启，默认true；不受speedScale影响。
  const bool CONTINUE_ON_STAGE_TIMEOUT = true;
  // 保护策略开关；false/true语义见对应if，保留原告警/中止选择；更改会改变实测安全行为。
  const bool ROLL_STALL_ABORT = false;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t STALL_WINDOW_MS = 220;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int STALL_MOVE_MIN = 12;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int STALL_CHECK_PWM = 200;
  // 分阶段实验开关；false会停在测试保持，必须取消后重启，默认true；不受speedScale影响。
  bool STAGE1_ON = true;
  // 分阶段实验开关；false会停在测试保持，必须取消后重启，默认true；不受speedScale影响。
  bool STAGE2_ON = true;
  // 分阶段实验开关；false会停在测试保持，必须取消后重启，默认true；不受speedScale影响。
  bool STAGE3_ON = true;
  // 阶段枚举；动作不调用公共复位。
  enum RollStage { R_TIP, R_INERTIA, R_PUSH, R_DONE };
  // 阶段枚举；动作不调用公共复位。
  enum RollPushState { P3_PUSH_OUT, P3_HOLD_AND_RF, P3_RETURN_AND_LB, P3_FINISHED };
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  RollStage rStage = R_DONE;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  RollPushState pushState = P3_FINISHED;
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool testHold = false;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t stageWallStart = 0;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float rollStageMs = 0.0f;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool rollStableTiming = false;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float rollStableStartMs = 0.0f;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t roll2HoldStart = 0;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  bool roll2HoldStarted = false;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t pushStateStart = 0;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool rollTotalWarned = false;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long rollADC[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  int rollPrevAdc[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool rollUnwrapReady = false;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long moveGoal[4] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long holdGoal[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool legArrived[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool rollMoveLocked[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  long pushStart[4] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long pushGoal[4] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long returnGoal[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t rollStallT0[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  long rollStallAdc[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool rollStallFlag[4] = {};
  ResetState state = ST_CENTER_HOLD;
  uint32_t stateStart = 0;
  /** longAbs：原阶段/轨迹步骤；主循环调用，有限执行。 */
  long longAbs(long value) {
    return value < 0 ? -value : value;
  }
  /** actionConfigurationValid：原阶段/轨迹步骤；主循环调用，有限执行。 */
  bool actionConfigurationValid() {
    for (int i = 0; i < 4; i++) {
      if (HEAD_SIGN[i] != 1 && HEAD_SIGN[i] != -1)
        return false;
      if (ROLL1_DIR[i] != BODY_HEAD && ROLL1_DIR[i] != BODY_TAIL)
        return false;
      if (CENTER[i] < 0 || CENTER[i] >= ADC_PERIOD)
        return false;
    }
    if (!isfinite(ROLL1_SPAN_RF) || ROLL1_SPAN_RF < 0.0f || ROLL1_SPAN_RF > MAX_SPAN_ADC)
      return false;
    if (!isfinite(ROLL1_SPAN_LF) || ROLL1_SPAN_LF < 0.0f || ROLL1_SPAN_LF > MAX_SPAN_ADC)
      return false;
    if (!isfinite(ROLL1_SPAN_RB) || ROLL1_SPAN_RB < 0.0f || ROLL1_SPAN_RB > MAX_SPAN_ADC)
      return false;
    if (!isfinite(ROLL1_SPAN_LB) || ROLL1_SPAN_LB < 0.0f || ROLL1_SPAN_LB > MAX_SPAN_ADC)
      return false;
    if (!isfinite(ROLL2_REAR_SPAN_RF) || ROLL2_REAR_SPAN_RF < 0.0f ||
        ROLL2_REAR_SPAN_RF > MAX_SPAN_ADC)
      return false;
    if (!isfinite(ROLL2_REAR_SPAN_LB) || ROLL2_REAR_SPAN_LB < 0.0f ||
        ROLL2_REAR_SPAN_LB > MAX_SPAN_ADC)
      return false;
    if (MAX_SPAN_ADC <= 0.0f || MAX_SPAN_ADC >= (float)ADC_PERIOD)
      return false;
    if (longAbs(ROLL3_PUSH_DELTA_LF) > (long)MAX_SPAN_ADC)
      return false;
    if (longAbs(ROLL3_PUSH_DELTA_RB) > (long)MAX_SPAN_ADC)
      return false;
    if (longAbs(ROLL3_RETURN_DELTA_LF) > (long)MAX_SPAN_ADC)
      return false;
    if (longAbs(ROLL3_RETURN_DELTA_RB) > (long)MAX_SPAN_ADC)
      return false;
    if (ROLL3_PUSH_DELTA_LF <= 0 || ROLL3_PUSH_DELTA_RB <= 0)
      return false;
    if (ROLL3_RETURN_DELTA_LF >= 0 || ROLL3_RETURN_DELTA_RB >= 0)
      return false;
    if (ROLL1_KP <= 0.0f || ROLL1_MIN_PWM <= 0 || ROLL1_MIN_PWM > ROLL1_MAX_PWM ||
        ROLL1_MAX_PWM > MAX_PWM)
      return false;
    if (ROLL2_KP <= 0.0f || ROLL2_MIN_PWM <= 0 || ROLL2_MIN_PWM > ROLL2_MAX_PWM ||
        ROLL2_MAX_PWM > MAX_PWM)
      return false;
    if (ROLL3_KP <= 0.0f || ROLL3_MIN_PWM <= 0 || ROLL3_MIN_PWM > ROLL3_MAX_PWM ||
        ROLL3_MAX_PWM > MAX_PWM)
      return false;
    if (ROLL1_DEADBAND < 0 || ROLL1_DONE_DEADBAND < ROLL1_DEADBAND)
      return false;
    if (ROLL2_DEADBAND < 0 || ROLL2_DONE_DEADBAND < ROLL2_DEADBAND)
      return false;
    if (ROLL3_DEADBAND < 0 || ROLL3_DONE_DEADBAND < ROLL3_DEADBAND)
      return false;
    if (ROLL1_MAX_MS < 200 || ROLL1_MAX_MS > 5000)
      return false;
    if (ROLL1_LF_DELAY_MS >= ROLL1_MAX_MS)
      return false;
    if (ROLL2_HOLD_MS > 3000 || ROLL2_MAX_MS > 5000)
      return false;
    if (ROLL3_HOLD_MS > 3000)
      return false;
    if (ROLL1_STABLE_MS > ROLL1_MAX_MS)
      return false;
    if (ROLL2_STABLE_MS > ROLL2_MAX_MS)
      return false;
    if (ROLL3_STABLE_MS > ROLL3_PUSH_MAX_MS)
      return false;
    if (ROLL3_STABLE_MS > ROLL3_HOLD_MAX_MS)
      return false;
    if (ROLL3_STABLE_MS > ROLL3_RETURN_MAX_MS)
      return false;
    if (ROLL3_RB_DELAY_MS >= ROLL3_PUSH_MAX_MS)
      return false;
    if (ROLL3_RF_DELAY_MS >= ROLL3_HOLD_MAX_MS)
      return false;
    if (ROLL3_LB_DELAY_MS >= ROLL3_RETURN_MAX_MS)
      return false;
    if (ROLL_TOTAL_MAX_MS < 2000 || ROLL_TOTAL_MAX_MS > 30000)
      return false;
    if (STALL_WINDOW_MS < 50 || STALL_WINDOW_MS > 1000)
      return false;
    if (STALL_MOVE_MIN < 0 || STALL_CHECK_PWM < 0 || STALL_CHECK_PWM > MAX_PWM)
      return false;
    if (speedScale < 0.05f || speedScale > 5.0f || !isfinite(speedScale))
      return false;
    return true;
  }
  /** finishAction：结束清理并通知调度器；此处不执行复位。 */

};
