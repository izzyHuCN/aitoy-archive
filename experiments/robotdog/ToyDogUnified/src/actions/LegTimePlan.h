#pragma once
#include <algorithm>
/** 单腿时间轨迹：只规划目标，不改PWM算法，不读取其他腿的位置。
 * 同一动作时间轴给四条腿采样，各腿有独立起点/终点/延迟/运动时长。
 * 连续ADC目标允许跨越0/4095，计划方向在整个段内固定。
 */
struct LegTimePlan {
  float from = 0, to = 0, duration = 0, delay = 0;
  bool smooth = false;
  int route = 0;
  void set(float start, float end, float moveMs, float delayMs = 0, bool ease = false,
           int fixedDirection = 0) {
    from = start; to = end; duration = std::max(0.0f, moveMs);
    delay = std::max(0.0f, delayMs); smooth = ease;
    route = fixedDirection > 0 ? 1 : fixedDirection < 0 ? -1 : 0;
  }
  float phase(float elapsed) const {
    if (elapsed < delay) return 0;
    return duration > 0 ? std::clamp((elapsed - delay) / duration, 0.0f, 1.0f) : 1;
  }
  float goal(float elapsed) const {
    float p = phase(elapsed);
    if (smooth) p = p * p * (3.0f - 2.0f * p);
    return from + (to - from) * p;
  }
  int direction() const { return route ? route : to > from ? 1 : to < from ? -1 : 0; }
  bool active(float elapsed) const { return elapsed >= delay; }
};
