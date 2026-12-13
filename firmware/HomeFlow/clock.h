/**
 * @file clock.h
 * @brief Software wall clock derived from millis() (no RTC on board).
 *
 * Time is tracked as absolute minutes since day 0, which makes "next
 * occurrence of HH:MM" a simple comparison. Demo mode accelerates time.
 */
#pragma once
#include <Arduino.h>
#include "config.h"

class Clock {
public:
  void begin(uint32_t nowMs) {
    absMin_ = START_TIME_MIN;
    accMs_  = 0;
    lastMs_ = nowMs;
    demo_   = DEMO_DEFAULT;
  }

  void update(uint32_t nowMs) {
    uint32_t dt = nowMs - lastMs_;        // Rollover-safe
    lastMs_ = nowMs;
    accMs_ += dt * (demo_ ? DEMO_SPEED : 1);
    while (accMs_ >= 60000UL) { accMs_ -= 60000UL; absMin_++; }
  }

  uint32_t now() const      { return absMin_; }
  uint16_t minOfDay() const { return (uint16_t)(absMin_ % 1440UL); }
  bool     demo() const     { return demo_; }
  void     setDemo(bool on) { demo_ = on; }

  /** Set the time of day, keeping the current day. */
  void set(uint16_t minOfDay) {
    absMin_ = (absMin_ / 1440UL) * 1440UL + minOfDay;
    accMs_ = 0;
  }

  /** Quiet hours may span midnight. */
  bool isQuiet() const {
    uint16_t t = minOfDay();
    return t >= QUIET_START_MIN || t < QUIET_END_MIN;
  }

  /** Next absolute minute (strictly in the future) matching minOfDay. */
  uint32_t next(uint16_t minOfDay) const {
    uint32_t t = (absMin_ / 1440UL) * 1440UL + minOfDay;
    if (t <= absMin_) t += 1440UL;
    return t;
  }

  /** Format as "HH:MM"; out must hold 6 bytes. */
  static void format(uint16_t minOfDay, char *out) {
    minOfDay %= 1440;
    uint8_t h = minOfDay / 60, m = minOfDay % 60;
    out[0] = '0' + h / 10; out[1] = '0' + h % 10; out[2] = ':';
    out[3] = '0' + m / 10; out[4] = '0' + m % 10; out[5] = '\0';
  }

private:
  uint32_t absMin_ = 0, accMs_ = 0, lastMs_ = 0;
  bool demo_ = true;
};
