/** FrontRollAction：前翻滚动作；参数值和阶段公式从 复位over+前翻滚over(2).txt 迁移。
 * 执行：各腿独立时间/PWM，不读取ADC；归中由原ResetService负责。
 * 时间：阶段轨迹按dt×本动作speedScale；墙钟停顿/保护按now差值，不能只凭_MS后缀判断。
 * 原SPAN/DELTA仅作固定计划参数；PWM=0..255。旧KP/捕获参数仅保留配置兼容，执行不纠偏。
 * 空闲腿使用原双路255刹车；阶段只由时间推进，受阻不反向纠偏。
 * 最后ROLL2的两前腿朝尾行程追加一整圈名义ADC行程；后腿沿用原窗口。
 * 调参只修改本类参数；所有生命周期复位由ActionManager统一执行。
 */
#pragma once
#include "ActionSupport.h"
#include "../app/ActionPolicy.h"
class FrontRollAction final : public ActionSupport {
 public:
  explicit FrontRollAction(Hardware& hardware) : ActionSupport(hardware, false) {}

  const char* name() const override {
    return "前翻滚";
  }
  ActionType type() const override {
    return ActionType::FrontRoll;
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
  /** 立即刹车并作废当前阶段；下一次begin从动作起点重新初始化，速度/调参保留。 */
  void cancel() override {
    ActionSupport::cancel();
    state = ST_MANUAL_BRAKE;
    stateStart = millis();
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
  float pulseTime(int i, float span, int minimum, int maximum) const {
    const float mean = 0.5f*float(minimum+maximum)/255.0f;
    return span <= 0 || mean <= 0 ? 0 : 1000.0f*span/(TIMED_NOMINAL_RATE[i]*mean);
  }
  void configureTimedProgram() {
    timedProgram.clear();

    const float wa=1000*FR_S1_A_SPAN_ADC/FR_S1_SPEED_A/FR_S1_TIME_SCALE_A;
    const float wb=1000*FR_S1_B_SPAN_ADC/FR_S1_SPEED_B/FR_S1_TIME_SCALE_B;
    auto& wind=timedProgram.add("WINDUP",std::max(wa,wb));
    for(int i=0;i<4;++i) wind.pulse(i,-HEAD_SIGN[i],i<2?wa:wb,FR_S1_MIN_PWM,FR_S1_MAX_PWM,0,false,15);
    if(FR_AFTER_WINDUP_PAUSE_MS) timedProgram.add("WINDUP-PAUSE",0,FR_AFTER_WINDUP_PAUSE_MS);
    const float ra=1000*FR_S2_A_SPAN_ADC/FR_S2_SPEED_A, rb=1000*FR_S2_B_SPAN_ADC/FR_S2_SPEED_B;
    auto& first=timedProgram.add("ROLL1",std::max(ra,rb));
    for(int i=0;i<4;++i) first.pulse(i,HEAD_SIGN[i]*(i<2?1:-1),i<2?ra:rb,FR_S2_APPROACH_PWM,i<2?FR_S2_PWM_A:FR_S2_PWM_B,0,false,20);
    const float extra=1000*FR_S34_REAR_EXTRA_SPAN_ADC/FR_S34_REAR_EXTRA_SPEED_ADC_S;
    auto& pause=timedProgram.add("PAUSE34",extra,FR_S34_REAR_START_DELAY_MS);
    // Coast delay uses wall time; rear motion starts after it on the motion clock.
    for(int i=2;i<4;++i) {
      pause.pulse(i,-HEAD_SIGN[i],extra,FR_S34_REAR_EXTRA_MIN_PWM,FR_S34_REAR_EXTRA_MAX_PWM,0,false,10);
      pause.legs[i].shape=TimedLegProgram::Coast;
      pause.legs[i].coastDelay=FR_S34_REAR_START_DELAY_MS;
    }
    pause.wallDuration=FR_S34_REAR_START_DELAY_MS;
    pause.motionDelayWall=FR_S34_REAR_START_DELAY_MS;
    pause.motionDuration=std::max(float(FR_S34_PAUSE_MS),extra);
    // Former feedback catch-up is now a scheduled brake, with the same pause length.
    timedProgram.add("ROLL2-READY",0,FR_S4_PRE_KICK_CATCHUP_MS+FR_S4_PRE_KICK_PAUSE_MS);
    // 整圈行程直接累加，不取ADC模；沿原朝尾方向延长前腿脉冲。
    const float sa=1000*(FR_S4_A_SPAN_ADC+FR_S4_FRONT_EXTRA_TAIL_SPAN_ADC)/FR_S4_SPEED_A;
    const float sb=1000*FR_S4_B_SPAN_ADC/FR_S4_SPEED_B;
    auto& second=timedProgram.add("ROLL2",std::max(sa,sb));
    for(int i=0;i<4;++i) second.pulse(i,HEAD_SIGN[i]*(i<2?-1:1),i<2?sa:sb,FR_S4_APPROACH_PWM,i<2?FR_S4_PWM_A:FR_S4_PWM_B,0,false,20);
    timedProgram.add("ROLL2-REAR-WAIT",0,FR_S4_REAR_CATCHUP_MS);
    auto& home=timedProgram.add("REAR-HEAD-PREHOME",0,FR_AFTER_ROLL2_REAR_HEAD_MAX_MS);
    // Planned rear offset only. Actual ADC and nearest-direction choice are not used.
    const float offset=-FR_S1_B_SPAN_ADC-FR_S2_B_SPAN_ADC-FR_S34_REAR_EXTRA_SPAN_ADC+FR_S4_B_SPAN_ADC;
    const float toCenter=std::fmod(-offset+4096.0f,4096.0f);
    const float span=std::min(FR_AFTER_ROLL2_REAR_HEAD_SPAN_ADC,toCenter);
    for(int i=2;i<4;++i) home.pulse(i,HEAD_SIGN[i],pulseTime(i,span,FR_AFTER_ROLL2_REAR_HEAD_MIN_PWM,FR_AFTER_ROLL2_REAR_HEAD_MAX_PWM),FR_AFTER_ROLL2_REAR_HEAD_MIN_PWM,FR_AFTER_ROLL2_REAR_HEAD_MAX_PWM,0,true,10);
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
  const int8_t FR_FIXED_ADC_RESPONSE_SIGN[4] = {-1, +1, -1, +1};
  // 运行时冻结方向/响应符号；由当前动作入口确定，不修改板级接线映射。
  int8_t actionAdcResponseSign[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool trailingCenterCaptured[4] = {};
  // 阶段枚举；动作不调用公共复位。
  enum FRStage {
    FR_WINDUP,
    FR_WINDUP_PAUSE,
    FR_ROLL1,
    FR_PAUSE34,
    FR_ROLL2_READY,
    FR_ROLL2,
    FR_ROLL2_REAR_WAIT,
    FR_REAR_HEAD_PREHOME,
    FR_DONE
  };
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float KP_TRACK = 1.35f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int MIN_PWM = 220;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int MOVE_DEADBAND = 4;
  // 本动作独立速度倍率；默认见右侧，调大缩短轨迹时间，墙钟超时/停顿不自动缩短；范围见validate。
  float speedScale = 1.2f;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int LEG_LF = 0;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int LEG_RF = 1;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int LEG_LB = 2;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int LEG_RB = 3;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int GROUP_A_FIRST = LEG_LF;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int GROUP_A_LAST = LEG_RF;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int GROUP_B_FIRST = LEG_LB;
  // 固定腿号/分组边界，LF=0 RF=1 LB=2 RB=3；不调参。
  const int GROUP_B_LAST = LEG_RB;
  // 身体朝向符号±1，用HEAD_SIGN换算到ADC方向；不可当成电气极性。
  const int BODY_HEAD = +1;
  // 身体朝向符号±1，用HEAD_SIGN换算到ADC方向；不可当成电气极性。
  const int BODY_TAIL = -1;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int FR_TRAJECTORY_TRACK_DEADBAND_ADC = 12;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int FR_TRAJECTORY_LOOKAHEAD_ADC = 140;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float FR_S1_A_SPAN_ADC = 500.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float FR_S1_B_SPAN_ADC = 400.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float FR_S1_SPEED_A = 4500.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float FR_S1_SPEED_B = 4500.0f;
  // 本阶段独立时间倍率，必须>0；调大缩短本组轨迹，与本动作speedScale共同作用。
  float FR_S1_TIME_SCALE_A = 0.6f;
  // 本阶段独立时间倍率，必须>0；调大缩短本组轨迹，与本动作speedScale共同作用。
  float FR_S1_TIME_SCALE_B = 0.6f;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float FR_S1_KP = 1.4f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_S1_MIN_PWM = 230, FR_S1_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int FR_S1_DEADBAND = 60;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t FR_AFTER_WINDUP_PAUSE_MS = 500;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float FR_S2_A_SPAN_ADC = 2280.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float FR_S2_B_SPAN_ADC = 2500.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_S2_PWM_A = 255;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_S2_PWM_B = 255;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float FR_S2_SPEED_A = 4500.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float FR_S2_SPEED_B = 4500.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_S2_APPROACH_PWM = 220;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int FR_S2_DECEL_ZONE_ADC = 280;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  int FR_S2_DEADBAND_ADC = 45;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  uint32_t FR_S2_B_MS = 1600;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  uint32_t FR_S2_A_MS = 1800;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float FR_S4_A_SPAN_ADC = 1365.0f;
  // 最后前腿朝尾追加名义行程：4096为一圈，0关闭；独立于原前腿行程，按时间/PWM执行。
  float FR_S4_FRONT_EXTRA_TAIL_SPAN_ADC = 3000.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float FR_S4_B_SPAN_ADC = 2500.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_S4_PWM_A = 255;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_S4_PWM_B = 255;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float FR_S4_SPEED_A = 4500.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float FR_S4_SPEED_B = 4500.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_S4_APPROACH_PWM = 250;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int FR_S4_DECEL_ZONE_ADC = 260;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  int FR_S4_DEADBAND_ADC = 45;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  uint32_t FR_S4_A_MS = 1400;
  // 毫秒参数，默认/公式见声明；用于阶段规划时才受speedScale影响，详细使用位置见参数词典。
  uint32_t FR_S4_B_MS = 1900;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t FR_S4_REAR_CATCHUP_MS = 200;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float FR_AFTER_ROLL2_REAR_HEAD_SPAN_ADC = 600.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_AFTER_ROLL2_REAR_HEAD_MIN_PWM = 190;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_AFTER_ROLL2_REAR_HEAD_MAX_PWM = 235;
  // 原动作参数，默认见声明；合法范围由validate约束，调参前核对使用它的轨迹/保护函数。
  const int FR_AFTER_ROLL2_REAR_HEAD_DECEL_ADC = 240;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int FR_AFTER_ROLL2_REAR_HEAD_DB_ADC = 20;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t FR_AFTER_ROLL2_REAR_HEAD_MAX_MS = 1000;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t FR_S4_PRE_KICK_CATCHUP_MS = 100;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t FR_S4_PRE_KICK_PAUSE_MS = 80;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float FR_S34_REAR_EXTRA_SPAN_ADC = 200.0f;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t FR_S34_REAR_START_DELAY_MS = 30;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float FR_S34_REAR_EXTRA_SPEED_ADC_S = 3500.0f;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float FR_S34_REAR_EXTRA_KP = 1.2f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_S34_REAR_EXTRA_MIN_PWM = 190;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int FR_S34_REAR_EXTRA_MAX_PWM = 235;
  // 毫秒参数；本段墙钟或轨迹用途见调用处及时间词典，不能统一除以speedScale；调大延长对应段。
  const uint32_t FR_S34_PAUSE_MS = 100;
  // 12位ADC目标软限位0..4095；仅校验，不改变原驱动公式，不受speedScale影响。
  const int SOFT_ADC_MIN = 0;
  // 12位ADC目标软限位0..4095；仅校验，不改变原驱动公式，不受speedScale影响。
  const int SOFT_ADC_MAX = 4095;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const float MAX_SPAN_ADC = 4000.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float MAX_SPEED_ADC_S = 100000.0f;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t STALL_WINDOW_MS = 220;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int STALL_MOVE_MIN = 12;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int STALL_CHECK_PWM = 200;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  FRStage rStage = FR_DONE;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t stageWallStart = 0;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float stageMs = 0.0f;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long moveStartADC[4] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long moveGoal[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float moveDurMs[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  long rollMoveStart[4] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long rollMoveGoal[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  int rollMoveDir[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool actionTargetLocked[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float stageTrajectoryDurationMs = 0.0f;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  bool pause34RearStarted = false;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float pause34RearStageStartMs = 0.0f;
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool roll2ReadyRearLocked[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool roll2ReadyBraking = false;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t roll2ReadyBrakeStart = 0;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long rearPreHomeGoal[4] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long rearPreHomeCenterGoal[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool rearPreHomeLocked[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  int frTimeKeyTarget = 0;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  long rollADC[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  int rollPrevAdc[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool rollUnwrapReady = false;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t stallT0[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  long stallAdc[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool stallFlag[4] = {};
  ResetState state = ST_CENTER_HOLD;
  uint32_t stateStart = 0;
  /** bodyShift：原阶段/轨迹步骤；主循环调用，有限执行。 */
  long bodyShift(int i, int bodyDir, long span) {
    return (long)HEAD_SIGN[i] * (long)bodyDir * span;
  }
  /** windupGoal：原阶段/轨迹步骤；主循环调用，有限执行。 */
  long windupGoal(int i) {
    float span = (i <= GROUP_A_LAST) ? FR_S1_A_SPAN_ADC : FR_S1_B_SPAN_ADC;
    return (long)CENTER[i] + bodyShift(i, BODY_TAIL, lroundf(span));
  }
  /** actionConfigurationValid：原阶段/轨迹步骤；主循环调用，有限执行。 */
  bool actionConfigurationValid() {
    for (int i = 0; i < 4; i++) {
      if (HEAD_SIGN[i] != 1 && HEAD_SIGN[i] != -1)
        return false;
      if (CENTER[i] < SOFT_ADC_MIN || CENTER[i] > SOFT_ADC_MAX)
        return false;
    }
    for (int i = 0; i < 4; i++) {
      if (FR_FIXED_ADC_RESPONSE_SIGN[i] != 1 && FR_FIXED_ADC_RESPONSE_SIGN[i] != -1)
        return false;
    }
    if (FR_TRAJECTORY_TRACK_DEADBAND_ADC <= 0 || FR_TRAJECTORY_TRACK_DEADBAND_ADC > 300)
      return false;
    if (FR_TRAJECTORY_LOOKAHEAD_ADC <= FR_TRAJECTORY_TRACK_DEADBAND_ADC ||
        FR_TRAJECTORY_LOOKAHEAD_ADC > 1000)
      return false;
    if (!isfinite(FR_S1_A_SPAN_ADC) || FR_S1_A_SPAN_ADC < 0.0f || FR_S1_A_SPAN_ADC > MAX_SPAN_ADC)
      return false;
    if (!isfinite(FR_S1_B_SPAN_ADC) || FR_S1_B_SPAN_ADC < 0.0f || FR_S1_B_SPAN_ADC > MAX_SPAN_ADC)
      return false;
    if (!isfinite(FR_S1_SPEED_A) || FR_S1_SPEED_A <= 0.0f || FR_S1_SPEED_A > MAX_SPEED_ADC_S)
      return false;
    if (!isfinite(FR_S1_SPEED_B) || FR_S1_SPEED_B <= 0.0f || FR_S1_SPEED_B > MAX_SPEED_ADC_S)
      return false;
    if (FR_S1_KP <= 0.0f || FR_S1_MIN_PWM <= 0 || FR_S1_MIN_PWM > FR_S1_MAX_PWM ||
        FR_S1_MAX_PWM > MAX_PWM)
      return false;
    if (FR_S1_DEADBAND < 0)
      return false;
    if (FR_S2_PWM_A < 100 || FR_S2_PWM_A > MAX_PWM || FR_S2_PWM_B < 100 || FR_S2_PWM_B > MAX_PWM)
      return false;
    if (FR_S4_PWM_A < 100 || FR_S4_PWM_A > MAX_PWM || FR_S4_PWM_B < 100 || FR_S4_PWM_B > MAX_PWM)
      return false;
    if (!isfinite(FR_S2_A_SPAN_ADC) || FR_S2_A_SPAN_ADC < 50.0f || FR_S2_A_SPAN_ADC > MAX_SPAN_ADC)
      return false;
    if (!isfinite(FR_S2_B_SPAN_ADC) || FR_S2_B_SPAN_ADC < 50.0f || FR_S2_B_SPAN_ADC > MAX_SPAN_ADC)
      return false;
    if (!isfinite(FR_S4_A_SPAN_ADC) || FR_S4_A_SPAN_ADC < 50.0f || FR_S4_A_SPAN_ADC > MAX_SPAN_ADC)
      return false;
    if (!isfinite(FR_S4_FRONT_EXTRA_TAIL_SPAN_ADC) || FR_S4_FRONT_EXTRA_TAIL_SPAN_ADC < 0.0f ||
        FR_S4_FRONT_EXTRA_TAIL_SPAN_ADC > float(ADC_PERIOD))
      return false;
    if (!isfinite(FR_S4_B_SPAN_ADC) || FR_S4_B_SPAN_ADC < 50.0f || FR_S4_B_SPAN_ADC > MAX_SPAN_ADC)
      return false;
    if (!isfinite(FR_S2_SPEED_A) || FR_S2_SPEED_A <= 0.0f || FR_S2_SPEED_A > MAX_SPEED_ADC_S)
      return false;
    if (!isfinite(FR_S2_SPEED_B) || FR_S2_SPEED_B <= 0.0f || FR_S2_SPEED_B > MAX_SPEED_ADC_S)
      return false;
    if (!isfinite(FR_S4_SPEED_A) || FR_S4_SPEED_A <= 0.0f || FR_S4_SPEED_A > MAX_SPEED_ADC_S)
      return false;
    if (!isfinite(FR_S4_SPEED_B) || FR_S4_SPEED_B <= 0.0f || FR_S4_SPEED_B > MAX_SPEED_ADC_S)
      return false;
    if (FR_S2_APPROACH_PWM <= 0 || FR_S2_APPROACH_PWM > FR_S2_PWM_A ||
        FR_S2_APPROACH_PWM > FR_S2_PWM_B)
      return false;
    if (FR_S4_APPROACH_PWM <= 0 || FR_S4_APPROACH_PWM > FR_S4_PWM_A ||
        FR_S4_APPROACH_PWM > FR_S4_PWM_B)
      return false;
    if (FR_S2_DEADBAND_ADC < 5 || FR_S2_DEADBAND_ADC >= FR_S2_DECEL_ZONE_ADC)
      return false;
    if (FR_S4_DEADBAND_ADC < 5 || FR_S4_DEADBAND_ADC >= FR_S4_DECEL_ZONE_ADC)
      return false;
    if (!isfinite(FR_S34_REAR_EXTRA_SPAN_ADC) || FR_S34_REAR_EXTRA_SPAN_ADC < 0.0f ||
        FR_S34_REAR_EXTRA_SPAN_ADC > MAX_SPAN_ADC)
      return false;
    if (!isfinite(FR_S34_REAR_EXTRA_SPEED_ADC_S) || FR_S34_REAR_EXTRA_SPEED_ADC_S <= 0.0f ||
        FR_S34_REAR_EXTRA_SPEED_ADC_S > MAX_SPEED_ADC_S)
      return false;
    if (!isfinite(FR_S34_REAR_EXTRA_KP) || FR_S34_REAR_EXTRA_KP <= 0.0f)
      return false;
    if (FR_S34_REAR_EXTRA_MIN_PWM <= 0 || FR_S34_REAR_EXTRA_MIN_PWM > FR_S34_REAR_EXTRA_MAX_PWM ||
        FR_S34_REAR_EXTRA_MAX_PWM > MAX_PWM)
      return false;
    if (FR_S34_REAR_START_DELAY_MS > 500)
      return false;
    if (FR_S2_A_MS < 50 || FR_S2_A_MS > 3000 || FR_S2_B_MS < 50 || FR_S2_B_MS > 3000)
      return false;
    if (FR_S4_A_MS < 50 || FR_S4_A_MS > 3000 || FR_S4_B_MS < 50 || FR_S4_B_MS > 3000)
      return false;
    if (FR_S34_PAUSE_MS > 3000)
      return false;
    if (FR_AFTER_WINDUP_PAUSE_MS > 5000)
      return false;
    if (FR_S4_REAR_CATCHUP_MS > 5000)
      return false;
    if (!isfinite(FR_AFTER_ROLL2_REAR_HEAD_SPAN_ADC) || FR_AFTER_ROLL2_REAR_HEAD_SPAN_ADC < 0.0f ||
        FR_AFTER_ROLL2_REAR_HEAD_SPAN_ADC > MAX_SPAN_ADC)
      return false;
    if (FR_AFTER_ROLL2_REAR_HEAD_MIN_PWM <= 0 ||
        FR_AFTER_ROLL2_REAR_HEAD_MIN_PWM > FR_AFTER_ROLL2_REAR_HEAD_MAX_PWM ||
        FR_AFTER_ROLL2_REAR_HEAD_MAX_PWM > MAX_PWM)
      return false;
    if (FR_AFTER_ROLL2_REAR_HEAD_DB_ADC <= 0 ||
        FR_AFTER_ROLL2_REAR_HEAD_DECEL_ADC <= FR_AFTER_ROLL2_REAR_HEAD_DB_ADC)
      return false;
    if (FR_AFTER_ROLL2_REAR_HEAD_MAX_MS == 0 || FR_AFTER_ROLL2_REAR_HEAD_MAX_MS > 5000)
      return false;
    if (FR_S4_PRE_KICK_CATCHUP_MS > 5000 || FR_S4_PRE_KICK_PAUSE_MS > 5000)
      return false;
    if (!isfinite(FR_S1_TIME_SCALE_A) || FR_S1_TIME_SCALE_A < 0.3f || FR_S1_TIME_SCALE_A > 3.0f)
      return false;
    if (!isfinite(FR_S1_TIME_SCALE_B) || FR_S1_TIME_SCALE_B < 0.3f || FR_S1_TIME_SCALE_B > 3.0f)
      return false;
    for (int i = 0; i < 4; i++) {
      long goal = windupGoal(i);
      if (goal < SOFT_ADC_MIN || goal > SOFT_ADC_MAX)
        return false;
    }
    if (STALL_WINDOW_MS < 50 || STALL_WINDOW_MS > 1000)
      return false;
    if (STALL_MOVE_MIN < 0 || STALL_CHECK_PWM < 0 || STALL_CHECK_PWM > MAX_PWM)
      return false;
    if (SOFT_ADC_MIN < 0 || SOFT_ADC_MAX > 4095 || SOFT_ADC_MIN >= SOFT_ADC_MAX)
      return false;
    if (MAX_SPAN_ADC <= 0.0f || MAX_SPAN_ADC >= (float)ADC_PERIOD)
      return false;
    if (speedScale < 0.05f || speedScale > 5.0f || !isfinite(speedScale))
      return false;
    return true;
  }
  /** finishAction：结束清理并通知调度器；此处不执行复位。 */

};
