/**
 * @file ui.cpp
 * @brief User interface implementation.
 */
#include "ui.h"
#include "hal.h"

// --- Helpers -----------------------------------------------------------------

static int8_t digitOf(uint8_t key) {
  for (uint8_t i = 0; i < 10; i++)
    if (KEY_DIGIT[i] == key) return (int8_t)i;
  return -1;
}

static PGM_P programName(uint8_t p) {
  if (p == 0) return PSTR("Short ");
  if (p == 1) return PSTR("Normal");
  return PSTR("Long  ");
}

void Ui::begin() { setMode(HOME); }

void Ui::setMode(Mode m) {
  mode_ = m;
  modeSince_ = millis();
  lastDraw_ = 0;               // Force immediate redraw
}

void Ui::message(PGM_P l0, PGM_P l1) {
  strncpy_P(msg_[0], l0, 16); msg_[0][16] = '\0';
  strncpy_P(msg_[1], l1, 16); msg_[1][16] = '\0';
  setMode(MESSAGE);
}

void Ui::messageRam(const char *l0, const char *l1) {
  strncpy(msg_[0], l0, 16); msg_[0][16] = '\0';
  strncpy(msg_[1], l1, 16); msg_[1][16] = '\0';
  setMode(MESSAGE);
}

void Ui::showTasks() {
  if (tasks_.active() && mode_ != SCHEDULE) setMode(TASKS);   // Never interrupt editing
}

// --- Input handling ----------------------------------------------------------

void Ui::onButton() { acknowledge(); }

void Ui::onKey(uint8_t key) {
  if (mode_ == SCHEDULE) onScheduleKey(key);
  else onHomeKey(key);
}

// Acknowledge button. With a faulty washer sensor it also confirms that the
// drum has been emptied.
void Ui::acknowledge() {
  if (washer_.state() == W_DONE && !washer_.sensorOk()) {
    washer_.confirmEmptied(clock_.now());
    message(PSTR("Thanks!"), PSTR("marked as empty"));
  } else if (mode_ == TASKS || mode_ == MESSAGE) {
    setMode(HOME);
  } else {
    showTasks();
  }
}

void Ui::onHomeKey(uint8_t key) {
  bool evening = tasks_.has(T_EVENING_ASK);

  if (key == KEY_PLAY || key == KEY_PREV || key == KEY_NEXT) {
    if (evening) tasks_.answerEvening();
    if (washer_.canSchedule()) openScheduleEditor(key == KEY_NEXT ? PRESET_B : PRESET_A);
    else if (evening) message(PSTR("Load the washer"), PSTR("then press PLAY"));
    else if (washer_.state() == W_EMPTY) message(PSTR("Washer is empty"), PSTR("load it first"));
    else {
      char b[17];
      strncpy_P(b, Washer::stateName(washer_.state()), 16); b[16] = '\0';
      messageRam("Washer is busy", b);
    }
  } else if (key == KEY_C) {
    if (evening) {
      tasks_.answerEvening();
      message(PSTR("OK, not tonight"), PSTR(""));
    } else if (washer_.cancel()) {
      message(PSTR("Schedule"), PSTR("cancelled"));
    } else {
      setMode(HOME);
    }
  } else if (key == KEY_MINUS) {
    if (notifier_.snooze(clock_.now(), tasks_.active())) message(PSTR("Snoozed"), PSTR("for 1 hour"));
    else message(PSTR("Can't snooze"), PSTR("now"));
  }
}

// --- Ready-at editor ---------------------------------------------------------
// Digits: HHMM (a fifth digit restarts entry). PREV/NEXT: presets A/B.
// MENU: cycle program. C: exit. PLAY: confirm.

void Ui::openScheduleEditor(int8_t choice) {
  choice_ = choice;
  nDigits_ = 0;
  program_ = settings_.program();
  setMode(SCHEDULE);
}

void Ui::onScheduleKey(uint8_t key) {
  int8_t d = digitOf(key);
  if (d >= 0) {
    if (choice_ != TYPED || nDigits_ == 4) { choice_ = TYPED; nDigits_ = 0; }
    digits_[nDigits_++] = (uint8_t)d;
  }
  else if (key == KEY_PREV) choice_ = PRESET_A;
  else if (key == KEY_NEXT) choice_ = PRESET_B;
  else if (key == KEY_MENU) program_ = (program_ + 1) % PROGRAM_COUNT;
  else if (key == KEY_C)    { setMode(HOME); return; }
  else if (key == KEY_PLAY) { confirmSchedule(); return; }
  else return;
  modeSince_ = millis();       // Activity resets the editor timeout
  lastDraw_ = 0;
}

void Ui::confirmSchedule() {
  uint32_t want;
  if (choice_ == PRESET_A)      want = clock_.next(settings_.preset(0));
  else if (choice_ == PRESET_B) want = clock_.next(settings_.preset(1));
  else {
    if (nDigits_ != 4) { message(PSTR("Type 4 digits"), PSTR("e.g. 1 8 0 0")); return; }
    uint8_t h = digits_[0] * 10 + digits_[1];
    uint8_t m = digits_[2] * 10 + digits_[3];
    if (h > 23 || m > 59) { nDigits_ = 0; message(PSTR("Not a valid time"), PSTR("try again")); return; }
    want = clock_.next(h * 60 + m);
  }
  if (!washer_.schedule(clock_.now(), want, program_)) {
    message(PSTR("Can't schedule"), PSTR("load it first"));
    return;
  }
  settings_.setProgram(program_);

  char a[17], b[17], t[6];
  Clock::format(washer_.startAt() % 1440, t);
  snprintf_P(a, sizeof a, PSTR("Start  %s"), t);
  Clock::format(washer_.readyAt() % 1440, t);
  bool moved = washer_.readyAt() != want;      // Request was clamped
  snprintf_P(b, sizeof b, moved ? PSTR("Earliest %s") : PSTR("Ready  %s"), t);
  messageRam(a, b);
}

// --- Rendering ---------------------------------------------------------------

void Ui::drawHome() {
  char l0[17], l1[17], t[6], r[6];
  Clock::format(clock_.minOfDay(), t);
  if (basket_.known()) snprintf_P(l0, sizeof l0, PSTR("%s Basket%3u%%"), t, basket_.percent());
  else                 snprintf_P(l0, sizeof l0, PSTR("%s Basket --"), t);

  Clock::format(washer_.readyAt() % 1440, r);
  if (!washer_.sensorOk() && (millis() / 1500) % 2) {
    strcpy_P(l1, PSTR("Sensor ERROR"));
  } else switch (washer_.state()) {
    case W_EMPTY:     strcpy_P(l1, PSTR("Washer empty")); break;
    case W_LOADED:    strcpy_P(l1, PSTR("Loaded PLAY=set")); break;
    case W_SCHEDULED: snprintf_P(l1, sizeof l1, PSTR("Ready at %s"), r); break;
    case W_WASHING:   snprintf_P(l1, sizeof l1, PSTR("Washing ->%s"), r); break;
    case W_SPINNING:  snprintf_P(l1, sizeof l1, PSTR("Spinning->%s"), r); break;
    case W_DONE:      snprintf_P(l1, sizeof l1, PSTR("Hang it! %lum"),
                                 (unsigned long)washer_.wetMinutes(clock_.now())); break;
  }
  halLcdLine(0, l0);
  halLcdLine(1, l1);
}

void Ui::drawTasks() {
  uint8_t list[TASK_COUNT], n = 0;
  for (uint8_t i = 0; i < TASK_COUNT; i++)
    if (tasks_.active() & (1 << i)) list[n++] = 1 << i;
  if (!n) { setMode(HOME); return; }
  uint8_t page = ((millis() - modeSince_) / TASKS_PAGE_MS) % n;
  char line[17];
  Tasks::text(list[page], 0, line); halLcdLine(0, line);
  Tasks::text(list[page], 1, line); halLcdLine(1, line);
}

void Ui::drawSchedule() {
  char l0[17], l1[17], t[6];
  if (choice_ == TYPED) {
    char d[4];
    for (uint8_t i = 0; i < 4; i++) d[i] = i < nDigits_ ? '0' + digits_[i] : '_';
    snprintf_P(l0, sizeof l0, PSTR("Ready: %c%c:%c%c"), d[0], d[1], d[2], d[3]);
  } else {
    uint8_t which = choice_ == PRESET_A ? 0 : 1;
    Clock::format(settings_.preset(which), t);
    snprintf_P(l0, sizeof l0, PSTR("Ready: %s %c"), t, which ? 'B' : 'A');
  }
  snprintf_P(l1, sizeof l1, PSTR("%S%3um PLAY"), programName(program_), PROGRAM_MIN[program_]);
  halLcdLine(0, l0);
  halLcdLine(1, l1);
}

void Ui::update(uint32_t ms) {
  uint32_t inMode = (ms >= modeSince_) ? (ms - modeSince_) : 0;
  if (mode_ == TASKS && (inMode > TASKS_VIEW_MS || !tasks_.active())) setMode(HOME);
  if (mode_ == MESSAGE && inMode > MESSAGE_MS) setMode(HOME);
  if (mode_ == SCHEDULE && inMode > EDITOR_TIMEOUT_MS) message(PSTR("Timed out"), PSTR("nothing changed"));

  if (lastDraw_ && ms - lastDraw_ < PERIOD_LCD_MS) return;
  lastDraw_ = ms ? ms : 1;
  switch (mode_) {
    case HOME:     drawHome(); break;
    case TASKS:    drawTasks(); break;
    case SCHEDULE: drawSchedule(); break;
    case MESSAGE:  halLcdLine(0, msg_[0]); halLcdLine(1, msg_[1]); break;
  }
}
