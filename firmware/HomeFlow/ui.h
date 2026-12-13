/**
 * @file ui.h
 * @brief User interface: 16x2 LCD screens, IR remote and acknowledge button.
 *
 * Screens: HOME, TASKS, SCHEDULE (ready-at editor), MESSAGE.
 */
#pragma once
#include <Arduino.h>
#include "config.h"
#include "clock.h"
#include "settings.h"
#include "basket.h"
#include "washer.h"
#include "tasks.h"
#include "notifier.h"

class Ui {
public:
  Ui(Clock &c, Settings &s, Basket &b, Washer &w, Tasks &t, Notifier &n)
    : clock_(c), settings_(s), basket_(b), washer_(w), tasks_(t), notifier_(n) {}

  void begin();
  void onKey(uint8_t key);
  void onButton();
  void showTasks();
  void update(uint32_t ms);     // Redraws at PERIOD_LCD_MS

private:
  enum Mode : uint8_t { HOME, TASKS, SCHEDULE, MESSAGE };
  enum Choice : int8_t { TYPED = -1, PRESET_A = 0, PRESET_B = 1 };

  void setMode(Mode m);
  void message(PGM_P line0, PGM_P line1);        // PROGMEM strings
  void messageRam(const char *l0, const char *l1);
  void onHomeKey(uint8_t key);
  void onScheduleKey(uint8_t key);
  void openScheduleEditor(int8_t choice);
  void confirmSchedule();
  void acknowledge();
  void drawHome();
  void drawTasks();
  void drawSchedule();

  Clock &clock_; Settings &settings_; Basket &basket_;
  Washer &washer_; Tasks &tasks_; Notifier &notifier_;

  Mode     mode_ = HOME;
  uint32_t modeSince_ = 0, lastDraw_ = 0;
  char     msg_[2][17];
  // Schedule editor state
  int8_t   choice_ = PRESET_A;
  uint8_t  digits_[4];
  uint8_t  nDigits_ = 0;
  uint8_t  program_ = 1;
};
