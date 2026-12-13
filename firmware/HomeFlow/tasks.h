/**
 * @file tasks.h
 * @brief Derives the set of open household tasks from system state.
 *
 * Tasks are stored as a bitmask. This module decides *what* is pending;
 * Notifier decides *how* and *when* to alert.
 */
#pragma once
#include <Arduino.h>
#include "config.h"
#include "basket.h"
#include "washer.h"

enum : uint8_t {
  T_BASKET_FULL = 1 << 0,   // Basket full while the washer is empty
  T_EVENING_ASK = 1 << 1,   // Evening prompt: wash tonight?
  T_WET         = 1 << 2,   // Cycle finished, laundry waiting (urgent)
  T_SENSOR      = 1 << 3    // Washer sensor fault
};
constexpr uint8_t T_URGENT = T_WET;
constexpr uint8_t TASK_COUNT = 4;

class Tasks {
public:
  void update(const Washer &w, const Basket &b, uint16_t minOfDay) {
    bool washerEmpty = w.state() == W_EMPTY;

    if (minOfDay != lastMin_) {
      lastMin_ = minOfDay;
      if (minOfDay == EVENING_CHECK_MIN && washerEmpty && b.known() &&
          b.percent() >= EVENING_MIN_FILL) eveningOpen_ = true;
      if (minOfDay == QUIET_END_MIN) eveningOpen_ = false;
    }
    if (!washerEmpty) eveningOpen_ = false;

    uint8_t t = 0;
    if (b.full() && washerEmpty)  t |= T_BASKET_FULL;
    if (eveningOpen_)             t |= T_EVENING_ASK;
    if (w.state() == W_DONE)      t |= T_WET;
    if (!w.sensorOk())            t |= T_SENSOR;
    bits_ = t;
  }

  void answerEvening() { eveningOpen_ = false; bits_ &= (uint8_t)~T_EVENING_ASK; }

  uint8_t active() const { return bits_; }
  bool    has(uint8_t t) const { return bits_ & t; }
  bool    urgent() const { return bits_ & T_URGENT; }

  /** LCD text for a task; out must hold 17 bytes. */
  static void text(uint8_t task, uint8_t row, char *out) {
    PGM_P s;
    switch (task) {
      case T_BASKET_FULL: s = row ? PSTR("Load washer")     : PSTR("Basket is full!"); break;
      case T_EVENING_ASK: s = row ? PSTR("PLAY=yes  C=no")  : PSTR("Wash tonight?");   break;
      case T_WET:         s = row ? PSTR("Hang it now!")    : PSTR("Washer finished"); break;
      case T_SENSOR:      s = row ? PSTR("check the wires") : PSTR("Washer sensor");   break;
      default:            s = PSTR(""); break;
    }
    strncpy_P(out, s, 16);
    out[16] = '\0';
  }

private:
  uint8_t  bits_ = 0;
  bool     eveningOpen_ = false;
  uint16_t lastMin_ = 0xFFFF;
};
