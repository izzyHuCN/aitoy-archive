/** Greeting-only position keeper. Target may be assigned before ADC-driven RISE.
 * No integral, relearning, arrival wait or stage timer; output is desired ADC direction.
 */
#pragma once
#include "../hardware/AdcMath.h"
#include <algorithm>
#include <cmath>
struct RearPositionHold {
  struct Config {
    int innerADC = 16, outerADC = 36, minimumPWM = 65, maximumPWM = 200;
    uint32_t confirmMS = 50;
    float filterMS = 30, kp = 1.4f, kd = 0.08f, risePWMPerSecond = 1200;
  };
  bool captured = false, primed = false;
  int targetADC = 0, activeSign = 0, pendingSign = 0;
  uint32_t previousNow = 0, pendingSince = 0;
  float error = 0, velocity = 0, magnitude = 0;
  void reset() { *this = RearPositionHold{}; }
  void setTarget(int value, uint32_t now) {
    reset(); captured = true; targetADC = AdcMath::normalizeADC(value);
    previousNow = now;
  }
  int command(int measured, bool valid, uint32_t now, const Config& c) {
    // A stale/rejected measurement cannot sustain motor drive. Preserve the
    // target on dropout; recovery must confirm displacement again.
    if (!valid || c.maximumPWM <= 0) {
      primed = false; activeSign = pendingSign = 0; magnitude = 0;
      previousNow = now; return 0;
    }
    if (!captured) {
      captured = true; targetADC = AdcMath::normalizeADC(measured);
      primed = true; error = velocity = magnitude = 0;
      previousNow = now; return 0;
    }
    const uint32_t elapsed = uint32_t(now-previousNow);
    previousNow = now;
    const float sample = float(AdcMath::circularSignedDelta(targetADC,measured));
    // ADC already passed the shared hardware filter. At arrival/crossing,
    // brake NOW rather than waiting for the extra error low-pass to catch up.
    if (std::fabs(sample)<=c.innerADC || (activeSign && sample*activeSign<=0)) {
      error=sample; velocity=magnitude=0; primed=true;
      activeSign=pendingSign=0; return 0;
    }
    if (!primed) {
      error = sample; velocity = 0; primed = true;
    } else if (elapsed > 0) {
      const float alpha = float(elapsed)/(c.filterMS+float(elapsed));
      const float old = error;
      error += alpha*(sample-error);
      // Positive velocity means measured ADC is increasing; damp approach
      // to the target before braking, with no derivative of a moving target.
      velocity += alpha*((old-error)*1000.0f/float(elapsed)-velocity);
    }
    const float distance = std::fabs(error);
    const int sign = error >= 0 ? 1 : -1;
    if (activeSign && (distance <= c.innerADC || sign != activeSign)) {
      activeSign = pendingSign = 0; magnitude = 0; return 0;
    }
    if (!activeSign) {
      if (distance < c.outerADC) { pendingSign = 0; magnitude = 0; return 0; }
      if (pendingSign != sign) { pendingSign = sign; pendingSince = now; }
      if (uint32_t(now-pendingSince) < c.confirmMS) return 0;
      activeSign = sign; pendingSign = 0;
    }
    const float effort = c.kp*distance-c.kd*velocity*float(activeSign);
    if (effort <= 0) { magnitude = 0; return 0; }
    const float desired = std::min(float(c.maximumPWM),std::max(float(c.minimumPWM),effort));
    // Rise gently; reaching the deadband or stopping always brakes immediately.
    magnitude = std::min(desired,magnitude+c.risePWMPerSecond*float(std::min<uint32_t>(elapsed,50))/1000.0f);
    return activeSign*int(std::lround(magnitude));
  }
};
