/**
 * @file washer.cpp
 * @brief Washer state machine implementation.
 */
#include "washer.h"

PGM_P Washer::stateName(WasherState s) {
  switch (s) {
    case W_EMPTY:     return PSTR("EMPTY");
    case W_LOADED:    return PSTR("LOADED");
    case W_SCHEDULED: return PSTR("SCHEDULED");
    case W_WASHING:   return PSTR("WASHING");
    case W_SPINNING:  return PSTR("SPINNING");
    case W_DONE:      return PSTR("DONE");
  }
  return PSTR("?");
}

void Washer::sample(int cm) {
  if (fakeFault_) cm = -1;
  if (cm < 0) {
    okCount_ = 0;
    if (failCount_ < 255) failCount_++;
    if (failCount_ >= SENSOR_FAIL_LIMIT) sensorOk_ = false;
    return;
  }
  failCount_ = 0;
  lastCm_ = cm;
  if (!sensorOk_ && ++okCount_ >= SENSOR_OK_LIMIT) {
    sensorOk_ = true;
    okCount_ = 0;
  }
  // Load detection threshold at the midpoint of the calibration points
  // (integer math on doubled values); the midpoint itself holds the state.
  int twice = 2 * cm, mid2 = emptyCm_ + loadedCm_;
  if (twice < mid2) inside_ = true;
  else if (twice > mid2) inside_ = false;
}

void Washer::update(uint32_t now) {
  switch (state_) {
    case W_EMPTY:
      if (sensorOk_ && inside_) state_ = W_LOADED;
      break;
    case W_LOADED:
      if (sensorOk_ && !inside_) state_ = W_EMPTY;
      break;
    case W_SCHEDULED:
      if (now >= startAt_) {
        bool hasLaundry = inside_ || !sensorOk_;   // On sensor fault, trust the user
        state_ = hasLaundry ? W_WASHING : W_EMPTY;
      }
      break;
    case W_WASHING:
      if (now >= spinAt_) state_ = W_SPINNING;
      break;
    case W_SPINNING:
      if (now >= readyAt_) { state_ = W_DONE; doneAt_ = now; }
      break;
    case W_DONE:
      if (sensorOk_ && !inside_) finishLoad(now);
      break;
  }
}

bool Washer::schedule(uint32_t now, uint32_t wantReady, uint8_t program) {
  if (!canSchedule() || program >= PROGRAM_COUNT) return false;
  uint32_t duration = PROGRAM_MIN[program];
  uint32_t earliest = now + duration;
  // Start as late as possible to minimise the time laundry sits wet.
  readyAt_ = (wantReady < earliest) ? earliest : wantReady;
  startAt_ = readyAt_ - duration;
  spinAt_  = readyAt_ - SPIN_MIN;
  state_ = W_SCHEDULED;
  return true;
}

bool Washer::cancel() {
  if (state_ != W_SCHEDULED) return false;
  state_ = inside_ ? W_LOADED : W_EMPTY;
  return true;
}

bool Washer::confirmEmptied(uint32_t now) {
  if (state_ != W_DONE) return false;
  inside_ = false;
  finishLoad(now);
  return true;
}

void Washer::finishLoad(uint32_t now) {
  lastWet_ = now - doneAt_;
  state_ = W_EMPTY;
}
