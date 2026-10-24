/** BackRollAction：后翻滚动作；参数值和阶段公式从 复位over+后翻滚over(2).txt 迁移。
 * 执行：各腿独立时间/PWM，不读取ADC；归中由原ResetService负责。
 * 时间：阶段轨迹按dt×本动作speedScale；墙钟停顿/保护按now差值，不能只凭_MS后缀判断。
 * 原SPAN/DELTA仅作固定计划参数；PWM=0..255。旧KP/捕获参数仅保留配置兼容，执行不纠偏。
 * 空闲腿使用原双路255刹车；阶段只由时间推进，受阻不反向纠偏。
 * 调参只修改本类参数；所有生命周期复位由ActionManager统一执行。
 */
#pragma once
#include "ActionSupport.h"
#include "../app/ActionPolicy.h"
class BackRollAction final : public ActionSupport {
 public:
  explicit BackRollAction(Hardware& hardware) : ActionSupport(hardware, false) {}

  const char* name() const override {
    return "后翻滚";
  }
  ActionType type() const override {
    return ActionType::BackRoll;
  }
  uint8_t version() const override {
    return 1;
  }
  /** now=当前millis；公共复位已完成后进入轨迹，初始化本次缓存，无等待。 */
  void begin(uint32_t now) override {
    startLifecycle();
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
  void printParameters() override { if(timedProgram.count==0) configureTimedProgram(); printTimedProgram(timedProgram); }
  const char* phase() override { return cancelled ? "CANCELLED" : finished ? "DONE" : timedProgram.phase(); }
  bool isTestHold() const override { return timedProgram.holding; }
  /** 立即刹车并作废当前阶段；下一次begin从动作起点重新初始化，速度/调参保留。 */
  void cancel() override {
    ActionSupport::cancel();
    state = ST_MANUAL_BRAKE;
    stateStart = millis();
    stageTestHold = false;
    stageMs = 0;
  }
  /** 合法返回true；起动及调速前校验，失败不驱动，保留原边界。 */
  bool validate() override {
    for(float rate : TIMED_NOMINAL_RATE) if(!isfinite(rate) || rate<=0) return false;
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
  // Initial time conversion estimate from the original 4500 ADC/s roll reference.
  // These four independent constants need mechanical calibration for exact angles.
  const float TIMED_NOMINAL_RATE[4] = {4500,4500,4500,4500};

  void configureTimedProgram() {
    timedProgram.clear();

    const float wa=1000*BR_S1_A_SPAN_ADC/BR_S1_SPEED_A,wb=1000*BR_S1_B_SPAN_ADC/BR_S1_SPEED_B;
    auto& wind=timedProgram.add("WINDUP",std::max(wa,wb),0,STAGE1_ON);
    for(int i=0;i<4;++i) wind.pulse(i,HEAD_SIGN[i]*(i<2?-1:1),i<2?wa:wb,BR_S1_MIN_PWM,BR_S1_MAX_PWM,0,false,10);
    if(BR_AFTER_WINDUP_PAUSE_MS) timedProgram.add("WINDUP-PAUSE",0,BR_AFTER_WINDUP_PAUSE_MS);
    const float fa=1000*(BR_S1_A_SPAN_ADC+BR_S2_SPAN_A)/BR_S2_SPEED_A;
    const float fb=1000*(BR_S1_B_SPAN_ADC+BR_S2_SPAN_B)/BR_S2_SPEED_B;
    auto& flip=timedProgram.add("FLIP",std::max(fa,fb),0,STAGE2_ON);
    for(int i=0;i<4;++i) flip.pulse(i,HEAD_SIGN[i]*(i<2?1:-1),i<2?fa:fb,BR_S2_MIN_PWM,BR_S2_MAX_PWM,0,false,20);
    const float pa=1000*BR_S2_EXTRA_PUSH_A_ADC/BR_S2_EXTRA_PUSH_SPEED_A,pb=1000*BR_S2_EXTRA_PUSH_B_ADC/BR_S2_EXTRA_PUSH_SPEED_B;
    if(pa>0 || pb>0) {
      auto& push=timedProgram.add("FLIP-PUSH",std::max(pa,pb),0,STAGE2_EXTRA_PUSH_ON);
      for(int i=0;i<4;++i) push.pulse(i,HEAD_SIGN[i]*(i<2?1:-1),i<2?pa:pb,BR_S2_EXTRA_PUSH_MIN_PWM,BR_S2_EXTRA_PUSH_MAX_PWM,0,false,10);
    }
    if(BR_AFTER_FLIP_PUSH_PAUSE_MS) timedProgram.add("FLIP-PAUSE",0,BR_AFTER_FLIP_PUSH_PAUSE_MS);
    const float ta=1000*BR_S3_SPAN_A/BR_S3_SPEED_A,tb=1000*BR_S3_SPAN_B/BR_S3_SPEED_B;
    auto& pivot=timedProgram.add("PIVOT",std::max(ta,tb),0,STAGE3_ON);
    for(int i=0;i<4;++i) pivot.pulse(i,-HEAD_SIGN[i],i<2?ta:tb,BR_S3_MIN_PWM,BR_S3_MAX_PWM,0,false,20);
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
    ST_MANUAL_BRAKE
  };
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  float target[4] = {};
  // 动作固定响应符号±1，0才使用复位学习结果；默认值保留，不在动作中探测。
  const int8_t BR_FIXED_ADC_RESPONSE_SIGN[4] = {-1, +1, -1, +1};
  // 运行时冻结方向/响应符号；由当前动作入口确定，不修改板级接线映射。
  int8_t actionAdcResponseSign[4] = {};

  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool stageTestHold = false;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  const char* stageTestHoldName = "";
  // 阶段枚举；动作不调用公共复位。
  enum RollStage { R_WINDUP, R_WINDUP_PAUSE, R_FLIP, R_FLIP_PUSH, R_FLIP_PAUSE, R_PIVOT, R_DONE };
  // 分阶段实验开关；false会停在测试保持，必须取消后重启，默认true；不受speedScale影响。
  bool STAGE1_ON = true;
  // 分阶段实验开关；false会停在测试保持，必须取消后重启，默认true；不受speedScale影响。
  bool STAGE2_ON = true;
  // 分阶段实验开关；false会停在测试保持，必须取消后重启，默认true；不受speedScale影响。
  bool STAGE2_EXTRA_PUSH_ON = true;
  // 分阶段实验开关；false会停在测试保持，必须取消后重启，默认true；不受speedScale影响。
  bool STAGE3_ON = true;
  // 分阶段实验开关；false会停在测试保持，必须取消后重启，默认true；不受speedScale影响。
  bool STAGE4_ON = true;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int LEG_LF = 0, LEG_RF = 1, LEG_LB = 2, LEG_RB = 3;
  // 身体朝向符号±1，用HEAD_SIGN换算到ADC方向；不可当成电气极性。
  const int BODY_HEAD = +1, BODY_TAIL = -1;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const float MAX_SPAN_ADC = 4000.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float MAX_SPEED_ADC_S = 100000.0f;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int BR_TRAJECTORY_LOOKAHEAD_ADC = 140;
  // 本动作独立速度倍率；默认见右侧，调大缩短轨迹时间，墙钟超时/停顿不自动缩短；范围见validate。
  float speedScale = 1.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float BR_S1_A_SPAN_ADC = 0.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float BR_S1_B_SPAN_ADC = 500.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float BR_S1_SPEED_A = 4500.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float BR_S1_SPEED_B = 4500.0f;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float BR_S1_KP = 1.4f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int BR_S1_MIN_PWM = 230, BR_S1_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int BR_S1_DEADBAND_A = 20, BR_S1_DEADBAND_B = 60;
  // 保护/告警墙钟毫秒；不随speedScale变；到时处理按原函数（继续/告警/刹车）保留。
  const uint32_t BR_S1_MAX_MS = 1500;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t BR_AFTER_WINDUP_PAUSE_MS = 100;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float BR_S2_SPAN_A = 2000.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float BR_S2_SPAN_B = 800.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float BR_S2_SPEED_A = 3300.0f, BR_S2_SPEED_B = 3500.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int BR_S2_MIN_PWM = 230, BR_S2_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int BR_S2_DEADBAND = 45;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int BR_S2_DECEL_ZONE_ADC = 280;
  // 保护/告警墙钟毫秒；不随speedScale变；到时处理按原函数（继续/告警/刹车）保留。
  const uint32_t BR_S2_MAX_MS = 2500;
  // 原动作参数，默认见声明；合法范围由validate约束，调参前核对使用它的轨迹/保护函数。
  float BR_S2_EXTRA_PUSH_A_ADC = 0.0f;
  // 原动作参数，默认见声明；合法范围由validate约束，调参前核对使用它的轨迹/保护函数。
  float BR_S2_EXTRA_PUSH_B_ADC = 0.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float BR_S2_EXTRA_PUSH_SPEED_A = 4500.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float BR_S2_EXTRA_PUSH_SPEED_B = 4500.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int BR_S2_EXTRA_PUSH_MIN_PWM = 220, BR_S2_EXTRA_PUSH_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int BR_S2_EXTRA_PUSH_DB_ADC = 30;
  // 原动作参数，默认见声明；合法范围由validate约束，调参前核对使用它的轨迹/保护函数。
  const int BR_S2_EXTRA_PUSH_DECEL_ADC = 220;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t BR_S2_EXTRA_PUSH_MAX_MS = 1200;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t BR_AFTER_FLIP_PUSH_PAUSE_MS = 100;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float BR_S3_SPAN_A = 1800.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float BR_S3_SPAN_B = 400.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float BR_S3_SPEED_A =  2000.0f, BR_S3_SPEED_B = 4500.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int BR_S3_MIN_PWM = 200, BR_S3_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int BR_S3_DEADBAND = 45;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int BR_S3_DECEL_ZONE_ADC = 280;
  // 保护/告警墙钟毫秒；不随speedScale变；到时处理按原函数（继续/告警/刹车）保留。
  const uint32_t BR_S3_MAX_MS = 2500;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t STALL_WINDOW_MS = 220;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int STALL_MOVE_MIN = 12, STALL_CHECK_PWM = 200;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  RollStage rStage = R_DONE;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t stageWallStart = 0;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float stageMs = 0.0f;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float stageTrajectoryDurationMs = 0.0f;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long rollADC[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  int rollPrevAdc[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool rollUnwrapReady = false;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  long rollMoveStart[4] = {}, rollMoveGoal[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  int rollMoveDir[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool actionTargetLocked[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t stallT0[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  long stallAdc[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool stallFlag[4] = {};
  ResetState state = ST_CENTER_HOLD;
  uint32_t stateStart = 0;
  /** finishAction：结束清理并通知调度器；此处不执行复位。 */

  /** actionConfigurationValid：原阶段/轨迹步骤；主循环调用，有限执行。 */
  bool actionConfigurationValid() {
    const float spans[] = {BR_S1_A_SPAN_ADC,       BR_S1_B_SPAN_ADC,      BR_S2_SPAN_A,
                           BR_S2_SPAN_B,           BR_S3_SPAN_A,          BR_S3_SPAN_B,
                           BR_S2_EXTRA_PUSH_A_ADC, BR_S2_EXTRA_PUSH_B_ADC};
    for (float span : spans)
      if (!isfinite(span) || span < 0.0f || span > MAX_SPAN_ADC)
        return false;
    const float speeds[] = {BR_S1_SPEED_A,
                            BR_S1_SPEED_B,
                            BR_S2_SPEED_A,
                            BR_S2_SPEED_B,
                            BR_S3_SPEED_A,
                            BR_S3_SPEED_B,
                            BR_S2_EXTRA_PUSH_SPEED_A,
                            BR_S2_EXTRA_PUSH_SPEED_B};
    for (float speed : speeds)
      if (!isfinite(speed) || speed <= 0.0f || speed > MAX_SPEED_ADC_S)
        return false;
    for (int i = 0; i < 4; i++) {
      if (HEAD_SIGN[i] != 1 && HEAD_SIGN[i] != -1)
        return false;
      if (BR_FIXED_ADC_RESPONSE_SIGN[i] != 1 && BR_FIXED_ADC_RESPONSE_SIGN[i] != -1)
        return false;
    }
    if (BR_S1_KP <= 0.0f || BR_S1_MIN_PWM <= 0 || BR_S1_MAX_PWM < BR_S1_MIN_PWM ||
        BR_S1_MAX_PWM > MAX_PWM)
      return false;
    if (BR_S2_MIN_PWM <= 0 || BR_S2_MAX_PWM < BR_S2_MIN_PWM || BR_S2_MAX_PWM > MAX_PWM)
      return false;
    if (BR_S3_MIN_PWM <= 0 || BR_S3_MAX_PWM < BR_S3_MIN_PWM || BR_S3_MAX_PWM > MAX_PWM)
      return false;
    if (BR_S2_EXTRA_PUSH_MIN_PWM <= 0 || BR_S2_EXTRA_PUSH_MAX_PWM < BR_S2_EXTRA_PUSH_MIN_PWM ||
        BR_S2_EXTRA_PUSH_MAX_PWM > MAX_PWM)
      return false;
    if (BR_S1_DEADBAND_A < 0 || BR_S1_DEADBAND_B < 0 || BR_S2_DEADBAND < 0 || BR_S3_DEADBAND < 0 ||
        BR_S2_EXTRA_PUSH_DB_ADC < 0)
      return false;
    if (BR_S2_DECEL_ZONE_ADC <= BR_S2_DEADBAND || BR_S3_DECEL_ZONE_ADC <= BR_S3_DEADBAND ||
        BR_S2_EXTRA_PUSH_DECEL_ADC <= BR_S2_EXTRA_PUSH_DB_ADC)
      return false;
    if (BR_TRAJECTORY_LOOKAHEAD_ADC <= std::max(BR_S1_DEADBAND_A, BR_S1_DEADBAND_B))
      return false;
    if (BR_S1_MAX_MS == 0 || BR_S2_MAX_MS == 0 || BR_S3_MAX_MS == 0 || BR_S2_EXTRA_PUSH_MAX_MS == 0)
      return false;
    if (BR_AFTER_WINDUP_PAUSE_MS > 5000 || BR_AFTER_FLIP_PUSH_PAUSE_MS > 5000)
      return false;
    return isfinite(speedScale) && speedScale >= 0.05f && speedScale <= 5.0f;
  }
};
