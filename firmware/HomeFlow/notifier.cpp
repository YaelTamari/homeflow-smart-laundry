/**
 * @file notifier.cpp
 * @brief Alert policy implementation.
 */
#include "notifier.h"
#include "hal.h"

bool Notifier::someoneHome(uint32_t now) const {
  return seen_ && now - lastPresence_ <= PRESENCE_WINDOW_MIN;
}

bool Notifier::announce(uint32_t now, bool urgent, bool quiet) {
  lastAnnounce_ = now;
  bool snoozed = now < snoozeUntil_;
  if (!quiet && !snoozed) {
    beepsLeft_ = urgent ? 3 : 1;
    beepFreq_  = urgent ? BEEP_URGENT_HZ : BEEP_GENTLE_HZ;
    beepMs_    = urgent ? BEEP_URGENT_MS : BEEP_GENTLE_MS;
    nextBeepMs_ = millis();
  }
  return true;
}

bool Notifier::onPresence(uint32_t now, uint8_t tasks, bool urgent, bool quiet) {
  bool arrived = !someoneHome(now);   // First motion after an idle window
  lastPresence_ = now;
  seen_ = true;
  if (tasks && arrived) return announce(now, urgent, quiet);
  return false;
}

bool Notifier::update(uint32_t now, uint32_t ms, uint8_t tasks, bool urgent, bool quiet) {
  bool show = false;

  uint8_t added = tasks & (uint8_t)~prevTasks_;
  prevTasks_ = tasks;
  if (added && someoneHome(now)) show = announce(now, urgent, quiet);

  if (tasks == 0) { snoozeCount_ = 0; snoozeUntil_ = 0; beepsLeft_ = 0; }

  if (urgent && someoneHome(now) && now - lastAnnounce_ >= URGENT_REPEAT_MIN)
    show = announce(now, urgent, quiet);

  bool blinkOn = (ms / PERIOD_BLINK_MS) & 1;
  bool red = urgent ? blinkOn : (tasks != 0);
  halStatusLeds(tasks == 0, red);

  if (beepsLeft_ && (int32_t)(ms - nextBeepMs_) >= 0) {
    halBeep(beepFreq_, beepMs_);
    beepsLeft_--;
    nextBeepMs_ = ms + 250;
  }
  return show;
}

bool Notifier::snooze(uint32_t now, uint8_t tasks) {
  if (!tasks || snoozeCount_ >= SNOOZE_MAX) return false;
  snoozeCount_++;
  snoozeUntil_ = now + SNOOZE_MIN;
  beepsLeft_ = 0;
  return true;
}
