/**
 * @file HomeFlow.ino
 * @brief HomeFlow - smart laundry assistant for Arduino Uno.
 *
 * Composition root and cooperative scheduler. The main loop is fully
 * non-blocking: each task runs when its own period elapses.
 *
 * Layering (a module may depend only on lower layers):
 *   5  HomeFlow.ino                       composition, scheduling
 *   4  ui, console                        user interaction
 *   3  basket, washer, tasks, notifier    domain logic
 *   2  clock, settings                    services
 *   1  hal                                hardware abstraction
 *   0  config                             configuration
 */
#include "config.h"
#include "hal.h"
#include "clock.h"
#include "settings.h"
#include "basket.h"
#include "washer.h"
#include "tasks.h"
#include "notifier.h"
#include "ui.h"
#include "console.h"

Clock    homeClock;
Settings settings;
Basket   basket;
Washer   washer;
Tasks    tasks;
Notifier notifier;
Ui       ui(homeClock, settings, basket, washer, tasks, notifier);
Console  console(homeClock, settings, basket, washer, tasks);

static uint32_t lastBasketMs = 0, lastWasherMs = 0;
static WasherState lastState = W_EMPTY;
static uint8_t     lastTasks = 0;

void setup() {
  console.begin();
  settings.load();
  console.applyCal();
  halInit();
  homeClock.begin(millis());
  ui.begin();
  console.printStatus();
}

// Emit event-log entries on washer state or task-set transitions.
static void reportChanges() {
  WasherState s = washer.state();
  if (s != lastState) {
    if (lastState == W_DONE && s == W_EMPTY) Console::event(F("WET_MIN"), washer.lastWetMinutes());
    Console::event(F("WASHER"), Washer::stateName(s));
    lastState = s;
  }
  uint8_t t = tasks.active();
  if (t != lastTasks) {
    if (t & ~lastTasks) Console::eventHex(F("TASK_ON"), t & ~lastTasks);
    if (lastTasks & ~t) Console::eventHex(F("TASK_OFF"), lastTasks & ~t);
    lastTasks = t;
  }
}

void loop() {
  uint32_t loopStartUs = micros();
  uint32_t ms = millis();
  homeClock.update(ms);
  uint32_t now = homeClock.now();
  console.poll();

  // Inputs
  uint32_t atMs, atUs;
  if (halTakePresence(atMs)) {
    if (notifier.onPresence(now, tasks.active(), tasks.urgent(), homeClock.isQuiet())) ui.showTasks();
    Console::event(F("PRESENCE_LAT_MS"), millis() - atMs);
  }
  if (halTakeButton(atUs)) {
    ui.onButton();
    Console::event(F("BTN_LAT_US"), micros() - atUs);
  }
  uint8_t key;
  if (halIrRead(key)) { Console::event(F("KEY"), (unsigned long)key); ui.onKey(key); }

  // Sensors (independent periods)
  if (ms - lastBasketMs >= PERIOD_BASKET_MS) { lastBasketMs = ms; basket.sample(halReadBasketCm()); }
  if (ms - lastWasherMs >= PERIOD_WASHER_MS) { lastWasherMs = ms; washer.sample(halReadWasherCm()); }

  // Domain logic
  washer.update(now);
  tasks.update(washer, basket, homeClock.minOfDay());
  reportChanges();

  // Outputs
  if (notifier.update(now, ms, tasks.active(), tasks.urgent(), homeClock.isQuiet())) ui.showTasks();
  ui.update(ms);

  console.recordLoop(micros() - loopStartUs);
}
