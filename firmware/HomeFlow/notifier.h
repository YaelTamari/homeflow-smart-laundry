/**
 * @file notifier.h
 * @brief Presence-aware alert policy: status LEDs and buzzer.
 *
 * - Green LED: no open tasks. Red: open task. Blinking red: urgent task.
 * - Audible alerts fire on arrival (motion after an idle window) or when a
 *   new task opens while someone is home; urgent tasks repeat periodically.
 * - Sound is suppressed during quiet hours and while snoozed.
 */
#pragma once
#include <Arduino.h>
#include "config.h"

class Notifier {
public:
  /** @return true if the task screen should be shown. */
  bool onPresence(uint32_t now, uint8_t tasks, bool urgent, bool quiet);

  /** Call every loop iteration. @return true if the task screen should be shown. */
  bool update(uint32_t now, uint32_t ms, uint8_t tasks, bool urgent, bool quiet);

  bool snooze(uint32_t now, uint8_t tasks);
  bool someoneHome(uint32_t now) const;

private:
  bool announce(uint32_t now, bool urgent, bool quiet);

  uint8_t  prevTasks_ = 0;
  bool     seen_ = false;
  uint32_t lastPresence_ = 0;
  uint32_t lastAnnounce_ = 0;
  uint32_t snoozeUntil_ = 0;
  uint8_t  snoozeCount_ = 0;
  uint8_t  beepsLeft_ = 0;     // Non-blocking beep sequencer
  uint16_t beepFreq_ = 0, beepMs_ = 0;
  uint32_t nextBeepMs_ = 0;
};
