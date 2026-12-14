/**
 * @file console.h
 * @brief Serial console: line-based command interface and event log.
 *
 * Every command is validated; malformed input yields "ERR <reason>" and has
 * no side effects. State changes are reported as "EVT ..." lines.
 */
#pragma once
#include <Arduino.h>
#include "config.h"
#include "clock.h"
#include "settings.h"
#include "basket.h"
#include "washer.h"
#include "tasks.h"

class Console {
public:
  Console(Clock &c, Settings &s, Basket &b, Washer &w, Tasks &t)
    : clock_(c), settings_(s), basket_(b), washer_(w), tasks_(t) {}

  void begin();
  void poll();
  void printStatus();
  void printCal();
  void applyCal();        // Push persisted calibration to the models
  void printDiag();
  void recordLoop(uint32_t us) { if (us > loopMaxUs_) loopMaxUs_ = us; }

  // Event log, e.g. "EVT WASHER DONE", "EVT WET_MIN=12"
  static void event(const __FlashStringHelper *what);
  static void event(const __FlashStringHelper *what, PGM_P value);
  static void event(const __FlashStringHelper *what, unsigned long value);
  static void eventHex(const __FlashStringHelper *what, uint8_t value);

private:
  void handle(char *line);
  static bool parseHHMM(const char *s, uint16_t &out);

  Clock &clock_; Settings &settings_; Basket &basket_; Washer &washer_; Tasks &tasks_;
  char    line_[UART_LINE_MAX + 1];
  uint8_t len_ = 0;
  bool    overflow_ = false;
  uint32_t loopMaxUs_ = 0;
};
