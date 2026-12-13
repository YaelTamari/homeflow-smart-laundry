/**
 * @file settings.h
 * @brief Persistent user settings and sensor calibration (EEPROM).
 *
 * All setters validate their input, so invalid data is never persisted.
 * A magic byte detects blank or incompatible EEPROM contents.
 */
#pragma once
#include <Arduino.h>
#include <EEPROM.h>
#include "config.h"

class Settings {
public:
  void load() {
    EEPROM.get(ADDR, d_);
    bool valid = d_.magic == MAGIC && d_.preset[0] < 1440 &&
                 d_.preset[1] < 1440 && d_.program < PROGRAM_COUNT;
    for (uint8_t i = 0; i < 4; i++) valid = valid && d_.cal[i] >= DIST_MIN_CM && d_.cal[i] <= DIST_MAX_CM;
    if (!valid) {
      d_.magic = MAGIC;
      d_.preset[0] = 7 * 60;
      d_.preset[1] = 18 * 60;
      d_.program = 1;
      d_.cal[CAL_BASKET_EMPTY]  = BASKET_EMPTY_CM;
      d_.cal[CAL_BASKET_FULL]   = BASKET_TOP_CM;
      d_.cal[CAL_WASHER_EMPTY]  = WASHER_EMPTY_CM;
      d_.cal[CAL_WASHER_LOADED] = WASHER_LOADED_CM;
      save();
    }
  }

  // Calibration points: raw sensor readings (cm) for each reference state.
  enum : uint8_t { CAL_BASKET_EMPTY, CAL_BASKET_FULL, CAL_WASHER_EMPTY, CAL_WASHER_LOADED };
  int cal(uint8_t which) const { return which < 4 ? d_.cal[which] : 0; }
  bool setCal(uint8_t which, int cm) {
    if (which >= 4 || cm < DIST_MIN_CM || cm > DIST_MAX_CM) return false;
    d_.cal[which] = (uint8_t)cm;
    save();
    return true;
  }
  void resetCal() {
    d_.cal[CAL_BASKET_EMPTY]  = BASKET_EMPTY_CM;
    d_.cal[CAL_BASKET_FULL]   = BASKET_TOP_CM;
    d_.cal[CAL_WASHER_EMPTY]  = WASHER_EMPTY_CM;
    d_.cal[CAL_WASHER_LOADED] = WASHER_LOADED_CM;
    save();
  }

  // "Ready at" presets: 0 = A, 1 = B (minute of day).
  uint16_t preset(uint8_t which) const { return d_.preset[which ? 1 : 0]; }
  bool setPreset(uint8_t which, uint16_t minOfDay) {
    if (which > 1 || minOfDay >= 1440) return false;
    d_.preset[which] = minOfDay;
    save();
    return true;
  }

  uint8_t program() const { return d_.program; }
  bool setProgram(uint8_t p) {
    if (p >= PROGRAM_COUNT) return false;
    if (p != d_.program) { d_.program = p; save(); }
    return true;
  }

private:
  struct Data {
    uint8_t  magic;
    uint16_t preset[2];
    uint8_t  program;
    uint8_t  cal[4];
  };
  static constexpr uint8_t MAGIC = 0xA8;   // Bump when the layout changes
  static constexpr int ADDR = 0;
  Data d_;

  void save() { EEPROM.put(ADDR, d_); }    // put() only rewrites changed bytes
};
