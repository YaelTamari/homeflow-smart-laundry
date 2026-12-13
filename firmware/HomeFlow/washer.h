/**
 * @file washer.h
 * @brief Washing-machine finite state machine.
 *
 *   EMPTY -> LOADED -> SCHEDULED -> WASHING -> SPINNING -> DONE -> EMPTY
 *
 * Hardware-independent: distance readings and the current time are injected,
 * which keeps the module fully unit-testable on the host.
 */
#pragma once
#include <Arduino.h>
#include "config.h"

enum WasherState : uint8_t { W_EMPTY, W_LOADED, W_SCHEDULED, W_WASHING, W_SPINNING, W_DONE };

class Washer {
public:
  void sample(int cm);                    // -1 = invalid reading
  void update(uint32_t now);              // now = absolute clock minutes

  /**
   * Schedule a cycle to finish at wantReady (0 = as soon as possible).
   * Requests earlier than now + program length are clamped.
   */
  bool schedule(uint32_t now, uint32_t wantReady, uint8_t program);
  bool cancel();
  bool confirmEmptied(uint32_t now);      // Manual override when the sensor is faulty
  void injectFault(bool on) { fakeFault_ = on; }

  void setThresholds(int emptyCm, int loadedCm) { emptyCm_ = emptyCm; loadedCm_ = loadedCm; }
  int  emptyCm() const  { return emptyCm_; }
  int  loadedCm() const { return loadedCm_; }

  WasherState state() const    { return state_; }
  bool     sensorOk() const    { return sensorOk_; }
  bool     canSchedule() const { return state_ == W_LOADED || (state_ == W_EMPTY && !sensorOk_); }
  int      lastCm() const      { return lastCm_; }
  uint32_t startAt() const     { return startAt_; }
  uint32_t readyAt() const     { return readyAt_; }
  uint32_t wetMinutes(uint32_t now) const { return state_ == W_DONE ? now - doneAt_ : 0; }
  uint32_t lastWetMinutes() const { return lastWet_; }

  static PGM_P stateName(WasherState s);

private:
  void finishLoad(uint32_t now);

  WasherState state_ = W_EMPTY;
  bool     inside_ = false;
  bool     sensorOk_ = true;
  bool     fakeFault_ = false;
  uint8_t  failCount_ = 0, okCount_ = 0;
  int      lastCm_ = -1;
  uint32_t startAt_ = 0, spinAt_ = 0, readyAt_ = 0, doneAt_ = 0;
  uint32_t lastWet_ = 0;
  int      emptyCm_ = WASHER_EMPTY_CM, loadedCm_ = WASHER_LOADED_CM;
};
