/** HandstandAction：倒立动作；参数值和阶段公式从 复位最终+倒立1最终(2).txt 迁移。
 * 执行：四腿全阶段ADC控制；前腿跪下/顶起后PWM拉回保持，后腿跟踪周期ADC目标。
 * 时间：阶段轨迹按dt×本动作speedScale；墙钟停顿/保护按now差值，不能只凭_MS后缀判断。
 * 前腿跪下/顶起目标锚定本次起始ADC；同一帧更新双腿进度，领先腿减速等另一腿。
 * 阶段只由时间推进，不等腿；位置目标固定，偏移后拉回，不学习方向或重新捕获下沉位置。
 * 调参只修改本类参数；所有生命周期复位由ActionManager统一执行。
 */
#pragma once
#include "ActionSupport.h"
#include "RearPositionHold.h"
#include "../app/ActionPolicy.h"
class HandstandAction final : public ActionSupport {
 public:
  explicit HandstandAction(Hardware& hardware) : ActionSupport(hardware, true) {}

  const char* name() const override {
    return "倒立";
  }
  ActionType type() const override {
    return ActionType::Handstand;
  }
  uint8_t version() const override {
    return 1;
  }
  /** now=当前millis；公共复位已完成后进入轨迹，初始化本次缓存，无等待。 */
  void begin(uint32_t now) override {
    startLifecycle();
    resetAdcState();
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
    Console.printf("HS front ADC travel kneel LF/RF=%d/%d; rise LF/RF=%d/%d; fixed initial-pose goals, paired progress sync\n",
                   int(lroundf(HS_S1_FRONT_SPAN_ADC))+HS_S1_FRONT_TRIM_ADC[0],
                   int(lroundf(HS_S1_FRONT_SPAN_ADC))+HS_S1_FRONT_TRIM_ADC[1],
                   int(lroundf(HS_S2_FRONT_SPAN_ADC))+HS_S2_FRONT_TRIM_ADC[0],
                   int(lroundf(HS_S2_FRONT_SPAN_ADC))+HS_S2_FRONT_TRIM_ADC[1]);
    for(int i=0;i<2;++i)
      Console.printf("HS leg%d kneel start/goal/progress/done=%d/%d/%ld/%d; rise=%d/%d/%ld/%d\n",i,
                     kneelTravel[i].startADC,kneelTravel[i].targetADC,kneelTravel[i].progress,kneelTravel[i].done?1:0,
                     riseTravel[i].startADC,riseTravel[i].targetADC,riseTravel[i].progress,riseTravel[i].done?1:0);
    Console.printf("HS ADC hold front PWM=%d..%d/%d..%d; rear=%d..%d/%d..%d; wave amp=%.0f/%.0f cycle=%lu ms x%d; all stages time-driven\n",
                   HS_FRONT_HOLD_MIN_PWM[0],HS_FRONT_HOLD_MAX_PWM[0],HS_FRONT_HOLD_MIN_PWM[1],HS_FRONT_HOLD_MAX_PWM[1],
                   HS_REAR_HOLD_MIN_PWM[0],HS_REAR_HOLD_MAX_PWM[0],HS_REAR_HOLD_MIN_PWM[1],HS_REAR_HOLD_MAX_PWM[1],
                   double(HS_S3B_AMP_ADC+HS_REAR_WAVE_TRIM_ADC[0]),double(HS_S3B_AMP_ADC+HS_REAR_WAVE_TRIM_ADC[1]),
                   (unsigned long)HS_S3B_CYCLE_MS,HS_S3B_CYCLES);
  }
  const char* phase() override { return cancelled ? "CANCELLED" : finished ? "DONE" : timedProgram.phase(); }
  bool isTestHold() const override { return timedProgram.holding; }
  /** 立即刹车并作废当前阶段；下一次begin从动作起点重新初始化，速度/调参保留。 */
  void cancel() override {
    ActionSupport::cancel();
    resetAdcState();
    state = ST_MANUAL_BRAKE;
    stateStart = millis();
    testHold = false;
    stageMs = 0;
  }
  /** 合法返回true；起动及调速前校验，失败不驱动，保留原边界。 */
  bool validate() override {
    for(float rate : TIMED_NOMINAL_RATE) if(!isfinite(rate) || rate<=0) return false;
    for(int i=0;i<2;++i) {
      const float kneel=HS_S1_FRONT_SPAN_ADC+HS_S1_FRONT_TRIM_ADC[i];
      const float rise=HS_S2_FRONT_SPAN_ADC+HS_S2_FRONT_TRIM_ADC[i];
      if(!isfinite(kneel) || kneel<=HS_S1_DEADBAND || kneel>=ADC_PERIOD/2 ||
         !isfinite(rise) || rise<=HS_S2_TRACK_DEADBAND || rise>=ADC_PERIOD/2) return false;
      const float amp=HS_S3B_AMP_ADC+HS_REAR_WAVE_TRIM_ADC[i];
      if(!isfinite(amp) || amp<=HS_S3B_DEADBAND || amp>HS_S3B_AMP_MAX_ADC ||
         HS_FRONT_HOLD_MIN_PWM[i]<0 || HS_FRONT_HOLD_MIN_PWM[i]>HS_FRONT_HOLD_MAX_PWM[i] || HS_FRONT_HOLD_MAX_PWM[i]>255 ||
         HS_REAR_HOLD_MIN_PWM[i]<0 || HS_REAR_HOLD_MIN_PWM[i]>HS_REAR_HOLD_MAX_PWM[i] || HS_REAR_HOLD_MAX_PWM[i]>255) return false;
    }
    if(HS_HOLD_INNER_ADC<0 || HS_HOLD_OUTER_ADC<=HS_HOLD_INNER_ADC ||
       HS_FRONT_SYNC_SLOW_ADC<0 || HS_FRONT_SYNC_STOP_ADC<=HS_FRONT_SYNC_SLOW_ADC ||
       HS_FRONT_SYNC_STOP_ADC>=HS_S1_FRONT_SPAN_ADC || HS_FRONT_SYNC_STOP_ADC>=HS_S2_FRONT_SPAN_ADC ||
       !isfinite(HS_REAR_WAVE_KD) || HS_REAR_WAVE_KD<0 ||
       !isfinite(HS_REAR_WAVE_FF_GAIN) || HS_REAR_WAVE_FF_GAIN<0 ||
       !isfinite(HS_REAR_WAVE_BRAKE_AHEAD_MS) || HS_REAR_WAVE_BRAKE_AHEAD_MS<0 || HS_REAR_WAVE_BRAKE_AHEAD_MS>200 ||
       !isfinite(HS_REAR_WAVE_RAMP_PWM_S) || HS_REAR_WAVE_RAMP_PWM_S<=0) return false;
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
  struct FrontTravel {
    bool captured=false, done=false;
    int startADC=0, targetADC=0, previousADC=0, direction=0, distance=0;
    long progress=0;
  };
  FrontTravel kneelTravel[2], riseTravel[2];
  int riseStageIndex=0, waveStageIndex=0, returnStageIndex=0;
  RearPositionHold poseHold[4];
  bool baseReady[4] = {};
  int baseADC[4] = {}, lastControlStage[4] = {-1,-1,-1,-1};
  struct RearWaveLoop {
    bool primed=false;
    int previousADC=0, sign=0;
    uint32_t previousNow=0;
    float velocity=0, magnitude=0;
  } rearWave[2];
  // 左前/右前：倒立支撑、跪下后的保持力度，独立于移动力度。
  const int HS_FRONT_HOLD_MIN_PWM[2] = {100, 100};
  const int HS_FRONT_HOLD_MAX_PWM[2] = {220, 220};
  // 左后/右后：准备、起身期间的固定ADC位置保持。
  const int HS_REAR_HOLD_MIN_PWM[2] = {80, 80};
  const int HS_REAR_HOLD_MAX_PWM[2] = {200, 200};
  const int HS_HOLD_INNER_ADC = 6, HS_HOLD_OUTER_ADC = 16;
  const int HS_REAR_WAVE_TRIM_ADC[2] = {0, 0};
  // 周期目标使用速度前馈；阻尼来自实测ADC速度，不是目标的导数。
  const float HS_REAR_WAVE_FF_GAIN = 1.0f;
  const float HS_REAR_WAVE_KD = 0.02f;
  const float HS_REAR_WAVE_RAMP_PWM_S = 6000.0f;
  const float HS_REAR_WAVE_BRAKE_AHEAD_MS = 25.0f;
  // 左前/右前独立标定修正；加到当前800/720行程上，单位ADC计数。
  const int HS_S1_FRONT_TRIM_ADC[2] = {0, 0};
  const int HS_S2_FRONT_TRIM_ADC[2] = {0, 0};
  // 比较归一化行程后的领先量；领先40 ADC开始减速，100 ADC时刹车等另一腿。
  const int HS_FRONT_SYNC_SLOW_ADC=40, HS_FRONT_SYNC_STOP_ADC=100;
  // Initial time conversion estimate from the original 4500 ADC/s roll reference.
  // These four independent constants need mechanical calibration for exact angles.
  const float TIMED_NOMINAL_RATE[4] = {4500,4500,4500,4500};

  void configureTimedProgram() {
    timedProgram.clear();

    const float pounceMs=1000*HS_S1_FRONT_SPAN_ADC/HS_S1_SPEED;
    auto& pounce=timedProgram.add("POUNCE",pounceMs,0,STAGE1_ON);
    for(int i=0;i<2;++i) pounce.pulse(i,-HEAD_SIGN[i],pounceMs,HS_S1_MIN_PWM,HS_S1_MAX_PWM,0,false,15);
    timedProgram.add("PAUSE",0,HS_S12_PAUSE_MS,STAGE2_ON);
    riseStageIndex=timedProgram.count;
    auto& rise=timedProgram.add("RISE",0,HS_S2_RUN_MS);
    const float riseMs=1000*(HS_S1_FRONT_SPAN_ADC+HS_S2_FRONT_SPAN_ADC)/HS_S2_SPEED;
    for(int i=0;i<2;++i) rise.pulse(i,HEAD_SIGN[i],riseMs,HS_S2_MIN_PWM,HS_S2_MAX_PWM,0,false,30);
    const float waveMs=float(HS_S3B_CYCLES)*HS_S3B_CYCLE_MS;
    waveStageIndex=timedProgram.count;
    auto& wave=timedProgram.add("WAVE",waveMs,0,STAGE3_ON);
    // Original rear sine goals used ADC-positive on BOTH rear motors, not HEAD_SIGN.
    for(int i=2;i<4;++i) {
      const int wavePWM=constrain(int(lroundf(255*6.2831853f*HS_S3B_AMP_ADC*1000/(float(HS_S3B_CYCLE_MS)*TIMED_NOMINAL_RATE[i]))),HS_S3B_MIN_PWM,HS_S3B_MAX_PWM);
      wave.oscillate(i,1,waveMs,float(HS_S3B_CYCLE_MS),HS_S3B_MIN_PWM,wavePWM,TimedLegProgram::SineSwing);
    }
    returnStageIndex=timedProgram.count;
    auto& back=timedProgram.add("RETURN",1000*HS_S3B_AMP_ADC/HS_S3C_SPEED,HS_S4_FRONT_MS,STAGE4_ON);
    for(int i=0;i<2;++i) back.pulse(i,-HEAD_SIGN[i],float(HS_S4_FRONT_MS),HS_S4_FRONT_MIN_PWM,HS_S4_FRONT_PWM,0,true,20);
    // These plans retain the original stage clocks; output is ADC feedback below.
  }

  int timedLegCommand(TimedLegProgram& program, int i, uint32_t now,
                      float wall, float speed) override {
    const auto& leg=program.stages[program.index].legs[i];
    const bool kneeling=program.index==0;
    const bool rising=program.index==riseStageIndex;
    // Both motors must use the same sensor frame, independent of output order.
    if(i==0 && (kneeling || rising)) refreshFrontPair(kneeling,now);
    (void)wall;
    const bool fresh=adcFilterReady[i] && adcCandidateAcceptedThisTick[i] &&
                     !adcLargeJumpRejectedThisTick[i] && !adcRecoveryPending[i];
    auto& hold=poseHold[i];
    if(!baseReady[i]) {
      if(!fresh) return 0;
      baseReady[i]=true; baseADC[i]=adc[i]; hold.setTarget(baseADC[i],now);
    }
    if(lastControlStage[i]!=program.index) {
      lastControlStage[i]=program.index;
      if(program.index==returnStageIndex) hold.setTarget(baseADC[i],now);
      if(i>=2 && program.index==waveStageIndex) rearWave[i-2]=RearWaveLoop{};
    }
    RearPositionHold::Config c;
    c.minimumPWM=i<2 ? HS_FRONT_HOLD_MIN_PWM[i] : HS_REAR_HOLD_MIN_PWM[i-2];
    c.maximumPWM=i<2 ? HS_FRONT_HOLD_MAX_PWM[i] : HS_REAR_HOLD_MAX_PWM[i-2];
    c.innerADC=HS_HOLD_INNER_ADC; c.outerADC=HS_HOLD_OUTER_ADC;
    if(program.index==returnStageIndex) {
      c.minimumPWM=i<2 ? HS_S4_FRONT_MIN_PWM : HS_S3C_MIN_PWM;
      c.maximumPWM=i<2 ? HS_S4_FRONT_PWM : HS_S3C_MAX_PWM;
      c.kp=i<2 ? HS_S4_FRONT_KP : HS_S3C_KP;
    }
    if(i>=2 && program.index==waveStageIndex) return rearWaveCommand(program,i,now,fresh,speed);
    if(i>=2 || (!kneeling && !rising)) return hold.command(adc[i],fresh,now,c);
    auto& move=kneeling ? kneelTravel[i] : riseTravel[i];
    if(!fresh) return hold.command(adc[i],false,now,c);
    const int peer=i^1;
    const bool peerFresh=adcFilterReady[peer] && adcCandidateAcceptedThisTick[peer] &&
                         !adcLargeJumpRejectedThisTick[peer] && !adcRecoveryPending[peer];
    if(!move.captured || !peerFresh) return hold.command(adc[i],false,now,c);
    if(move.done) return hold.command(adc[i],fresh,now,c);
    const float remaining=float(move.distance-move.progress);
    const int minimum=kneeling ? HS_S1_MIN_PWM : HS_S2_MIN_PWM;
    const int maximum=kneeling ? HS_S1_MAX_PWM : HS_S2_MAX_PWM;
    const float kp=kneeling ? HS_S1_KP : HS_S2_KP;
    const int floor=remaining<=HS_TRACK_APPROACH_ZONE_ADC ? HS_TRACK_NEAR_PWM : minimum;
    int magnitude=constrain(int(lroundf(kp*remaining)),floor,maximum);
    // Retain the original start ramp and stage time limits.
    if(leg.ramp>0) {
      const float gain=std::min(1.0f,program.motionElapsed/leg.ramp);
      magnitude=std::min(magnitude,int(lroundf(minimum+(maximum-minimum)*gain)));
    }
    const auto& other=kneeling ? kneelTravel[peer] : riseTravel[peer];
    if(!other.captured) return 0;
    const float nominal=frontSpan(kneeling,i), peerNominal=frontSpan(kneeling,peer);
    const float lead=(float(other.distance-other.progress)/peerNominal-remaining/nominal)*nominal;
    if(lead>=HS_FRONT_SYNC_STOP_ADC) return 0;
    if(lead>HS_FRONT_SYNC_SLOW_ADC) {
      const float gain=float(HS_FRONT_SYNC_STOP_ADC-lead)/float(HS_FRONT_SYNC_STOP_ADC-HS_FRONT_SYNC_SLOW_ADC);
      magnitude=int(lroundf(float(magnitude)*gain));
    }
    return move.direction*magnitude;
  }

  int frontSpan(bool kneeling,int i) const {
    return int(lroundf(kneeling ? HS_S1_FRONT_SPAN_ADC : HS_S2_FRONT_SPAN_ADC))+
           (kneeling ? HS_S1_FRONT_TRIM_ADC[i] : HS_S2_FRONT_TRIM_ADC[i]);
  }
  void refreshFrontPair(bool kneeling,uint32_t now) {
    for(int i=0;i<2;++i) {
      const bool fresh=adcFilterReady[i] && adcCandidateAcceptedThisTick[i] &&
                       !adcLargeJumpRejectedThisTick[i] && !adcRecoveryPending[i];
      if(!fresh) continue;
      if(!baseReady[i]) {
        baseReady[i]=true; baseADC[i]=adc[i]; poseHold[i].setTarget(baseADC[i],now);
      }
      auto& move=kneeling ? kneelTravel[i] : riseTravel[i];
      if(!move.captured) {
        move.captured=true; move.startADC=move.previousADC=adc[i];
        move.direction=(kneeling ? -1 : 1)*HEAD_SIGN[i];
        const int knee=baseADC[i]-HEAD_SIGN[i]*frontSpan(true,i);
        move.targetADC=normalizeADC(kneeling ? knee : knee+HEAD_SIGN[i]*frontSpan(false,i));
        // Use the fixed planned knee as the RISE anchor. Sag during PAUSE
        // cannot redefine the final support pose or cause another full turn.
        move.distance=circularSignedDelta(move.targetADC,move.startADC)*move.direction;
        poseHold[i].setTarget(move.targetADC,now);
      } else {
        move.progress+=long(circularSignedDelta(adc[i],move.previousADC))*move.direction;
        move.previousADC=adc[i];
      }
      const int deadband=kneeling ? HS_S1_DEADBAND : HS_S2_TRACK_DEADBAND;
      if(move.progress>=move.distance-deadband) move.done=true;
    }
  }

  int rearWaveCommand(const TimedLegProgram& program,int i,uint32_t now,bool fresh,float speed) {
    auto& loop=rearWave[i-2];
    if(!fresh) { loop=RearWaveLoop{}; return 0; }
    const uint32_t elapsed=loop.primed ? uint32_t(now-loop.previousNow) : 0;
    if(!loop.primed) { loop.primed=true; loop.previousADC=adc[i]; }
    else if(elapsed>0) {
      const float measured=float(circularSignedDelta(adc[i],loop.previousADC))*1000.0f/float(elapsed);
      const float alpha=float(elapsed)/(30.0f+float(elapsed));
      loop.velocity+=alpha*(measured-loop.velocity);
    }
    loop.previousADC=adc[i]; loop.previousNow=now;
    const float amplitude=HS_S3B_AMP_ADC+HS_REAR_WAVE_TRIM_ADC[i-2];
    const float phase=2.0f*PI_F*program.motionElapsed/float(HS_S3B_CYCLE_MS);
    const int target=normalizeADC(baseADC[i]+int(lroundf(amplitude*sinf(phase))));
    const float error=float(circularSignedDelta(target,adc[i]));
    const float goalSpeed=amplitude*2.0f*PI_F*1000.0f/float(HS_S3B_CYCLE_MS)*cosf(phase)*speed;
    float effort=HS_S3B_KP*error+HS_REAR_WAVE_FF_GAIN*255.0f*goalSpeed/TIMED_NOMINAL_RATE[i]-HS_REAR_WAVE_KD*loop.velocity;
    const int position=circularSignedDelta(adc[i],baseADC[i]);
    // Allow for outward momentum before the ADC endpoint. Inward correction
    // remains available even outside this predicted stopping boundary.
    const float positiveMargin=HS_S3B_DEADBAND+std::max(0.0f,loop.velocity)*HS_REAR_WAVE_BRAKE_AHEAD_MS/1000.0f;
    const float negativeMargin=HS_S3B_DEADBAND+std::max(0.0f,-loop.velocity)*HS_REAR_WAVE_BRAKE_AHEAD_MS/1000.0f;
    if((position>=amplitude-positiveMargin && effort>0) ||
       (position<=-amplitude+negativeMargin && effort<0) ||
       (fabsf(error)<=HS_S3B_DEADBAND && fabsf(goalSpeed)<60.0f) || fabsf(effort)<1.0f) {
      loop.magnitude=0; loop.sign=0; return 0;
    }
    const int sign=effort>0 ? 1 : -1;
    if(loop.sign && sign!=loop.sign) { loop.sign=0; loop.magnitude=0; return 0; }
    loop.sign=sign;
    const float desired=std::min(float(HS_S3B_MAX_PWM),std::max(float(HS_S3B_MIN_PWM),fabsf(effort)));
    loop.magnitude=std::min(desired,loop.magnitude+HS_REAR_WAVE_RAMP_PWM_S*float(std::min<uint32_t>(elapsed,50))/1000.0f);
    return sign*int(lroundf(loop.magnitude));
  }

  void resetAdcState() {
    for(auto& move : kneelTravel) move=FrontTravel{};
    for(auto& move : riseTravel) move=FrontTravel{};
    for(int i=0;i<4;++i) {
      poseHold[i].reset(); baseReady[i]=false; baseADC[i]=0; lastControlStage[i]=-1;
    }
    for(auto& loop : rearWave) loop=RearWaveLoop{};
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
  enum HSStage {
    HS_S1_POUNCE,
    HS_S12_PAUSE,
    HS_S2_RISE,
    HS_S3A_REARBACK,
    HS_S3B_WAVE,
    HS_S4_RETURN,
    HS_SETTLE,
    HS_DONE
  };
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float KP_TRACK = 1.35f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int MIN_PWM = 220;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int MOVE_DEADBAND = 4;
  // 毫秒参数；本段墙钟或轨迹用途见调用处及时间词典，不能统一除以speedScale；调大延长对应段。
  const uint32_t ACTION_RUN_MS = 0;
  // 本动作独立速度倍率；默认见右侧，调大缩短轨迹时间，墙钟超时/停顿不自动缩短；范围见validate。
  float speedScale = 1.0f;
  // 数学圆周率，弧度；固定常量，不用于调参。
  const float PI_F = 3.14159265f;
  // ADC分区/提前量/校验边界；默认见声明，调大改变捕获/减速时机或允许范围；不直接受speedScale影响。
  const int HS_TRACK_APPROACH_ZONE_ADC = 180;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int HS_TRACK_NEAR_PWM = 80;
  // ADC计数/角度的原日志估算系数；机械角度仍需标定，控制以ADC为准。
  const float ADC_PER_DEG = 13.3f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float HS_S1_FRONT_SPAN_ADC = 800.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float HS_S1_SPEED = 3000.0f;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float HS_S1_KP = 1.4f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int HS_S1_MIN_PWM = 230, HS_S1_MAX_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HS_S1_DEADBAND = 40;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t HS_S1_MAX_MS = 1500;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  uint32_t HS_S12_PAUSE_MS = 800;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float HS_S2_FRONT_SPAN_ADC = 720.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float HS_S2_SPEED = 720.0f;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float HS_S2_KP = 1.0f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int HS_S2_MIN_PWM = 180, HS_S2_MAX_PWM = 230;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HS_S2_TRACK_DEADBAND = 10;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HS_S2_DEADBAND = 40;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t HS_S2_RUN_MS = 3000;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float HS_S3A_REAR_SPAN_ADC = 100.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float HS_S3A_SPEED = 700.0f;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float HS_S3A_KP = 1.2f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int HS_S3A_MIN_PWM = 80, HS_S3A_MAX_PWM = 220;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HS_S3A_DEADBAND = 30;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t HS_S3A_MAX_MS = 1000;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  float HS_S3B_AMP_ADC = 500.0f;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const float HS_S3B_AMP_MAX_ADC = 900.0f;
  // 完整往复周期数，正整数；调大延长动作，单周期时间另由CYCLE_MS和speedScale确定。
  int HS_S3B_CYCLES = 5;
  // 阶段时间轴毫秒；按dt×speedScale推进，倍率大实际时间短；调大延长本段，范围见validate。
  uint32_t HS_S3B_CYCLE_MS = 900;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float HS_S3B_KP = 1.4f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int HS_S3B_MIN_PWM = 80, HS_S3B_MAX_PWM = 220;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HS_S3B_DEADBAND = 20;
  // 毫秒参数；本段墙钟或轨迹用途见调用处及时间词典，不能统一除以speedScale；调大延长对应段。
  uint32_t HS_S4_FRONT_MS = 800;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float HS_S4_FRONT_KP = 1.4f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int HS_S4_FRONT_MIN_PWM = 180;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int HS_S4_FRONT_PWM = 255;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HS_S4_FRONT_TRACK_DEADBAND = 8;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HS_S4_FRONT_SEAT_DEADBAND = 25;
  // 保护/告警墙钟毫秒；不随speedScale变；到时处理按原函数（继续/告警/刹车）保留。
  const uint32_t HS_S4_FRONT_WARN_MS = 5000;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  float HS_S3C_SPEED = 300.0f;
  // 位置比例力度（PWM/ADC）；必须>0，调大纠偏更强，易冲过头；不直接受speedScale缩放。
  const float HS_S3C_KP = 1.2f;
  // 8位PWM力度0..255，MIN不得大于MAX；调大推力/发热增加，默认见声明；speedScale不直接缩放PWM。
  const int HS_S3C_MIN_PWM = 80, HS_S3C_MAX_PWM = 220;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HS_S3C_DEADBAND = 20;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t HS_SETTLE_MS = 300;
  // ADC停止/捕获容差，非负且小于该段行程；调大更早停，调小更精确但易抖；不随speedScale变。
  const int HS_SETTLE_DEADBAND = 20;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t HS_SETTLE_WARN_MS = 3000;
  // 12位ADC目标软限位0..4095；仅校验，不改变原驱动公式，不受speedScale影响。
  const int SOFT_ADC_MIN = 0;
  // 12位ADC目标软限位0..4095；仅校验，不改变原驱动公式，不受speedScale影响。
  const int SOFT_ADC_MAX = 4095;
  // ADC行程/偏置，默认与方向见声明；调大摆幅增加，目标必须通过validate软限位校验；不直接受speedScale影响。
  const float MAX_SPAN_ADC = 2000.0f;
  // 名义轨迹速度ADC/s，必须>0；调大缩短轨迹，实际时间还受speedScale影响，墙钟限时不变。
  const float MAX_SPEED_ADC_S = 100000.0f;
  // 真实墙钟毫秒阈值；不随speedScale变，调大延长停顿/保护等待；范围和用途见validate及调用处。
  const uint32_t HS_TOTAL_MAX_MS = 15000;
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
  // 分阶段实验开关；false会停在测试保持，必须取消后重启，默认true；不受speedScale影响。
  bool STAGE4_ON = true;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  HSStage gStage = HS_DONE;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t stageWallStart = 0;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t riseStartMs = 0;
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool riseFrontLocked[2] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  float waveCenterADC[2] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float stageMs = 0.0f;
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  float moveStartADC[4] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  float moveGoal[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float moveDurMs[4] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  float holdGoal[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool rearSeated[2] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool frontSeated[2] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  float frontReturnStart[2] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  float frontReturnGoal[2] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  float frontUnwrappedADC[2] = {};
  // 运行时位置/目标缓存；环形解包累计量可超出0..4095，begin按本次实测位置初始化。
  int frontPreviousADC[2] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool testHold = false;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t hsStart = 0;
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t settleStableStart = 0;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool stageTimeoutWarned = false;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool totalTimeoutWarned = false;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool actionRunLimitWarned = false;
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  bool stageLegCaptured[4] = {};
  // 运行时计时缓存；墙钟用uint32_t差值，阶段时钟由update累加；begin/cancel重置推进状态。
  uint32_t stallT0[4] = {};
  // 本动作运行缓存；不与其他动作共享，不作为全局调参值。
  int stallAdc[4] = {};
  // 运行时锁定/到达/测试标志；只在本动作内使用，下次begin重新初始化。
  bool stallFlag[4] = {};
  ResetState state = ST_CENTER_HOLD;
  uint32_t stateStart = 0;
  /** pounceGoal：原阶段/轨迹步骤；主循环调用，有限执行。 */
  float pounceGoal(int i) {
    return (float)CENTER[i] + HEAD_SIGN[i] * (-HS_S1_FRONT_SPAN_ADC);
  }
  /** riseGoal：原阶段/轨迹步骤；主循环调用，有限执行。 */
  float riseGoal(int i) {
    return (float)CENTER[i] + HEAD_SIGN[i] * (-HS_S1_FRONT_SPAN_ADC + HS_S2_FRONT_SPAN_ADC);
  }
  /** actionConfigurationValid：原阶段/轨迹步骤；主循环调用，有限执行。 */
  bool actionConfigurationValid() {
    for (int i = 0; i < 4; i++) {
      if (HEAD_SIGN[i] != 1 && HEAD_SIGN[i] != -1)
        return false;
      if (CENTER[i] < SOFT_ADC_MIN || CENTER[i] > SOFT_ADC_MAX)
        return false;
    }
    if (!isfinite(HS_S1_FRONT_SPAN_ADC) || HS_S1_FRONT_SPAN_ADC < 100.0f ||
        HS_S1_FRONT_SPAN_ADC > MAX_SPAN_ADC)
      return false;
    if (!isfinite(HS_S1_SPEED) || HS_S1_SPEED <= 0.0f || HS_S1_SPEED > MAX_SPEED_ADC_S)
      return false;
    if (HS_S1_KP <= 0.0f || HS_S1_MIN_PWM <= 0 || HS_S1_MIN_PWM > HS_S1_MAX_PWM ||
        HS_S1_MAX_PWM > MAX_PWM)
      return false;
    if (HS_S1_DEADBAND < 0 || HS_S1_MAX_MS < 100 || HS_S1_MAX_MS > 5000)
      return false;
    if (HS_S12_PAUSE_MS > 1000)
      return false;
    if (!isfinite(HS_S2_FRONT_SPAN_ADC) || HS_S2_FRONT_SPAN_ADC < 60.0f ||
        HS_S2_FRONT_SPAN_ADC > MAX_SPAN_ADC)
      return false;
    if (!isfinite(HS_S2_SPEED) || HS_S2_SPEED <= 0.0f || HS_S2_SPEED > MAX_SPEED_ADC_S)
      return false;
    if (HS_S2_KP <= 0.0f || HS_S2_MIN_PWM <= 0 || HS_S2_MIN_PWM > HS_S2_MAX_PWM ||
        HS_S2_MAX_PWM > MAX_PWM)
      return false;
    if (HS_S2_DEADBAND < 0 || HS_S2_TRACK_DEADBAND < 0 ||
        HS_S2_TRACK_DEADBAND >= HS_TRACK_APPROACH_ZONE_ADC || HS_S2_RUN_MS < 200 ||
        HS_S2_RUN_MS > 8000)
      return false;
    if (HS_TRACK_NEAR_PWM <= 0 || HS_TRACK_NEAR_PWM > HS_S1_MIN_PWM ||
        HS_TRACK_NEAR_PWM > HS_S2_MIN_PWM || HS_TRACK_NEAR_PWM > HS_S3A_MIN_PWM ||
        HS_TRACK_NEAR_PWM > HS_S3B_MIN_PWM || HS_TRACK_NEAR_PWM > HS_S3C_MIN_PWM)
      return false;
    if (HS_TRACK_APPROACH_ZONE_ADC <= HS_S1_DEADBAND ||
        HS_TRACK_APPROACH_ZONE_ADC <= HS_S2_DEADBAND ||
        HS_TRACK_APPROACH_ZONE_ADC <= HS_S3A_DEADBAND ||
        HS_TRACK_APPROACH_ZONE_ADC <= HS_S3B_DEADBAND ||
        HS_TRACK_APPROACH_ZONE_ADC <= HS_S3C_DEADBAND)
      return false;
    if (!isfinite(HS_S3A_REAR_SPAN_ADC) || HS_S3A_REAR_SPAN_ADC < 20.0f ||
        HS_S3A_REAR_SPAN_ADC > 800.0f)
      return false;
    if (!isfinite(HS_S3A_SPEED) || HS_S3A_SPEED <= 0.0f || HS_S3A_SPEED > MAX_SPEED_ADC_S)
      return false;
    if (HS_S3A_KP <= 0.0f || HS_S3A_MIN_PWM <= 0 || HS_S3A_MIN_PWM > HS_S3A_MAX_PWM ||
        HS_S3A_MAX_PWM > MAX_PWM)
      return false;
    if (HS_S3A_DEADBAND < 0 || HS_S3A_MAX_MS < 100 || HS_S3A_MAX_MS > 4000)
      return false;
    if (!isfinite(HS_S3B_AMP_ADC) || HS_S3B_AMP_ADC < 50.0f || HS_S3B_AMP_ADC > HS_S3B_AMP_MAX_ADC)
      return false;
    if (HS_S3B_CYCLES < 1 || HS_S3B_CYCLES > 10)
      return false;
    if (HS_S3B_CYCLE_MS < 200 || HS_S3B_CYCLE_MS > 3000)
      return false;
    if (HS_S3B_KP <= 0.0f || HS_S3B_MIN_PWM <= 0 || HS_S3B_MIN_PWM > HS_S3B_MAX_PWM ||
        HS_S3B_MAX_PWM > MAX_PWM)
      return false;
    if (HS_S3B_DEADBAND < 0)
      return false;
    if (HS_S4_FRONT_MS < 100 || HS_S4_FRONT_MS > 4000)
      return false;
    if (HS_S4_FRONT_KP <= 0.0f || HS_S4_FRONT_MIN_PWM <= 0 ||
        HS_S4_FRONT_MIN_PWM > HS_S4_FRONT_PWM || HS_S4_FRONT_PWM > MAX_PWM)
      return false;
    if (HS_S4_FRONT_TRACK_DEADBAND < 0 || HS_S4_FRONT_SEAT_DEADBAND < HS_S4_FRONT_TRACK_DEADBAND ||
        HS_S4_FRONT_WARN_MS <= HS_S4_FRONT_MS)
      return false;
    if (!isfinite(HS_S3C_SPEED) || HS_S3C_SPEED <= 0.0f || HS_S3C_SPEED > MAX_SPEED_ADC_S)
      return false;
    if (HS_S3C_KP <= 0.0f || HS_S3C_MIN_PWM <= 0 || HS_S3C_MIN_PWM > HS_S3C_MAX_PWM ||
        HS_S3C_MAX_PWM > MAX_PWM)
      return false;
    if (HS_S3C_DEADBAND < 0)
      return false;
    if (HS_SETTLE_MS == 0 || HS_SETTLE_MS > 3000 || HS_SETTLE_DEADBAND < 0 ||
        HS_SETTLE_WARN_MS <= HS_SETTLE_MS)
      return false;
    if (HS_TOTAL_MAX_MS < 2000 || HS_TOTAL_MAX_MS > 60000)
      return false;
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
    for (int i = 0; i < 2; i++) {
      if (pounceGoal(i) < (float)SOFT_ADC_MIN || pounceGoal(i) > (float)SOFT_ADC_MAX)
        return false;
      if (riseGoal(i) < (float)SOFT_ADC_MIN || riseGoal(i) > (float)SOFT_ADC_MAX)
        return false;
    }
    for (int i = 2; i < 4; i++) {
      if ((float)CENTER[i] - HS_S3B_AMP_ADC < (float)SOFT_ADC_MIN ||
          (float)CENTER[i] + HS_S3B_AMP_ADC > (float)SOFT_ADC_MAX)
        return false;
    }
    return true;
  }
  /** finishAction：结束清理并通知调度器；此处不执行复位。 */

};
