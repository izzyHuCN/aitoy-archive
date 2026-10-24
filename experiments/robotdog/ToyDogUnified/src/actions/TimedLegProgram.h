/** Four independent motor time windows. No sensor input and no leg-arrival state.
 * A stage can require wall time, motion time (dt * speed), or both.
 * An idle leg uses the original hardware brake; coast is explicit.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
struct TimedLegProgram {
  enum Shape : uint8_t { Pulse, Swing, SineSwing, Shake, Coast, FrontStep };
  struct Leg {
    float delay = 0, duration = 0, period = 0, brakeTail = 0, coastDelay = 0;
    int direction = 0, minimum = 0, maximum = 0;
    // Optional drive after this leg's movement window. Default zero keeps the
    // original brake behavior. No position measurement or arrival condition.
    int supportDirection = 0, supportPWM = 0, supportStartPWM = 0;
    float supportRamp = 0;
    bool wallClock = false, scalePWM = false;
    Shape shape = Pulse;
    float ramp = 0;
    int command(float wall, float motion, float speed) const {
      const float t = (wallClock ? wall : motion) - delay;
      if (t < 0) return 0;
      if (t >= duration) {
        if (supportDirection == 0 || supportPWM <= 0) return 0;
        const float p = supportRamp > 0 ? std::min(1.0f,(t-duration)/supportRamp) : 1.0f;
        const int pwm = int(std::lround(supportStartPWM+(supportPWM-supportStartPWM)*p));
        return supportDirection*std::max(0,std::min(255,pwm));
      }
      if (direction == 0) return 0;
      float gain = 1;
      int sign = direction;
      if (shape == FrontStep) {
        const float p=t/duration;
        if (p<0.25f) gain=std::sin(3.141592654f*p/0.25f);
        else if (p<0.65f) return 0;
        else if (p<0.85f) { sign=-sign; gain=std::sin(3.141592654f*(p-0.65f)/0.20f); }
        else return 0;
      } else if (shape == Swing || shape == SineSwing) {
        const float p = std::fmod(t, period) / period;
        const float v = shape == Swing ? std::sin(6.283185307f*p) : std::cos(6.283185307f*p);
        if (std::fabs(v) < 0.0001f) return 0;
        sign *= v > 0 ? 1 : -1;
        gain = std::fabs(v);
      } else if (shape == Shake) {
        const float p = std::fmod(t, period);
        if (p >= period - brakeTail) return 0;
        sign *= (int(t/period) & 1) ? -1 : 1;
      } else if (ramp > 0) {
        // Gentle start/end determined solely by time, never by measured position.
        gain = std::min(1.0f, std::min(t/ramp, (duration-t)/ramp));
      }
      float pwm = minimum + (maximum-minimum)*gain;
      if (scalePWM) pwm *= speed;
      const int magnitude = std::max(0, std::min(255, int(std::lround(pwm))));
      return sign*magnitude;
    }
  };
  struct Stage {
    const char* name = "DONE";
    float wallDuration = 0, motionDuration = 0, motionDelayWall = 0;
    bool enabled = true;
    Leg legs[4];
    void pulse(int i, int dir, float duration, int minimum, int maximum,
               float delay=0, bool wall=false, float ramp=0, bool scalePWM=false) {
      Leg& p = legs[i];
      p.direction=dir; p.duration=std::max(0.0f,duration); p.delay=delay;
      p.minimum=minimum; p.maximum=maximum; p.wallClock=wall;
      p.ramp=ramp; p.scalePWM=scalePWM;
    }
    void oscillate(int i, int dir, float duration, float period, int minimum,
                   int maximum, Shape shape=Swing, bool wall=false, float brakeTail=0) {
      pulse(i,dir,duration,minimum,maximum,0,wall);
      legs[i].period=period; legs[i].shape=shape; legs[i].brakeTail=brakeTail;
    }
  };
  static constexpr int CAPACITY = 12;
  Stage stages[CAPACITY];
  int count = 0, index = 0;
  uint32_t wallStart = 0;
  float motionElapsed = 0;
  bool holding = false;
  void clear() { count=0; index=0; motionElapsed=0; holding=false; }
  Stage& add(const char* name, float motion=0, float wall=0, bool enabled=true) {
    Stage& s=stages[count++]; s=Stage{};
    s.name=name; s.motionDuration=motion; s.wallDuration=wall; s.enabled=enabled;
    return s;
  }
  void begin(uint32_t now) { index=0; wallStart=now; motionElapsed=0; holding=false; }
  bool advance(uint32_t now, uint32_t dt, float speed) {
    if (index>=count || holding) return index>=count;
    if (!stages[index].enabled) { holding=true; return false; }
    Stage& s=stages[index];
    const float wall=float(uint32_t(now-wallStart));
    const float before=std::max(0.0f,wall-float(dt));
    motionElapsed += (std::max(0.0f,wall-s.motionDelayWall)-
                      std::max(0.0f,before-s.motionDelayWall))*speed;
    if (float(uint32_t(now-wallStart))>=s.wallDuration && motionElapsed>=s.motionDuration) {
      ++index; wallStart=now; motionElapsed=0;
      if (index<count && !stages[index].enabled) holding=true;
    }
    return index>=count;
  }
  const char* phase() const { return index<count ? stages[index].name : "DONE"; }
};
