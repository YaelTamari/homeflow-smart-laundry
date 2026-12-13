/**
 * @file basket.h
 * @brief Laundry-basket fill model.
 *
 * Converts a distance reading into a fill percentage and a hysteretic
 * "full" flag. Hardware-independent: readings are injected by the caller.
 */
#pragma once
#include <Arduino.h>
#include "config.h"

class Basket {
public:
  /** @param cm Distance to the laundry surface, or -1 for an invalid reading. */
  void sample(int cm) {
    if (cm < 0) return;                    // Hold last valid value
    lastCm_ = cm;
    if (emptyCm_ <= fullCm_) { pct_ = 0; full_ = false; return; }   // Invalid calibration
    int pct = (int)(emptyCm_ - cm) * 100 / (emptyCm_ - fullCm_);
    pct_ = (uint8_t)constrain(pct, 0, 100);
    if (pct_ >= BASKET_FULL_PCT) full_ = true;
    else if (pct_ < BASKET_RELEASE_PCT) full_ = false;
  }

  void setRange(int emptyCm, int fullCm) { emptyCm_ = emptyCm; fullCm_ = fullCm; }
  int  emptyCm() const { return emptyCm_; }
  int  fullCm() const  { return fullCm_; }

  bool    known() const   { return pct_ != UNKNOWN; }
  uint8_t percent() const { return pct_; }
  bool    full() const    { return full_; }
  int     lastCm() const  { return lastCm_; }

private:
  static constexpr uint8_t UNKNOWN = 255;
  uint8_t pct_ = UNKNOWN;
  bool full_ = false;
  int  lastCm_ = -1;
  int  emptyCm_ = BASKET_EMPTY_CM, fullCm_ = BASKET_TOP_CM;
};
