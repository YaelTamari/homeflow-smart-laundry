/**
 * @file console.cpp
 * @brief Serial console implementation.
 */
#include "console.h"
#include "hal.h"

void Console::begin() {
  Serial.begin(UART_BAUD);
  Serial.println(F("HomeFlow ready. Type HELP"));
}

// --- Calibration -------------------------------------------------------------

void Console::applyCal() {
  basket_.setRange(settings_.cal(Settings::CAL_BASKET_EMPTY), settings_.cal(Settings::CAL_BASKET_FULL));
  washer_.setThresholds(settings_.cal(Settings::CAL_WASHER_EMPTY), settings_.cal(Settings::CAL_WASHER_LOADED));
}

void Console::printCal() {
  Serial.print(F("CAL basket empty=")); Serial.print(basket_.emptyCm());
  Serial.print(F(" full="));             Serial.print(basket_.fullCm());
  Serial.print(F(" | washer empty="));   Serial.print(washer_.emptyCm());
  Serial.print(F(" loaded="));           Serial.println(washer_.loadedCm());
  if (basket_.emptyCm() - basket_.fullCm() < 2)
    Serial.println(F("WARN basket: empty must read at least 2 cm more than full"));
  if (washer_.emptyCm() - washer_.loadedCm() < 2)
    Serial.println(F("WARN washer: empty must read at least 2 cm more than loaded"));
}

// --- Diagnostics -------------------------------------------------------------

void Console::printDiag() {
  Serial.print(F("DIAG loop_max_us=")); Serial.print(loopMaxUs_);
  Serial.print(F(" free_ram=")); Serial.println(halFreeRam());
}

// --- Event log ---------------------------------------------------------------

void Console::event(const __FlashStringHelper *what) {
  Serial.print(F("EVT ")); Serial.println(what);
}
void Console::event(const __FlashStringHelper *what, PGM_P value) {
  Serial.print(F("EVT ")); Serial.print(what); Serial.print(' ');
  Serial.println((const __FlashStringHelper *)value);
}
void Console::event(const __FlashStringHelper *what, unsigned long value) {
  Serial.print(F("EVT ")); Serial.print(what); Serial.print('='); Serial.println(value);
}
void Console::eventHex(const __FlashStringHelper *what, uint8_t value) {
  Serial.print(F("EVT ")); Serial.print(what); Serial.print(F(" 0x")); Serial.println(value, HEX);
}

// --- Line input --------------------------------------------------------------

void Console::poll() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r' || c == '\n') {
      if (overflow_) Serial.println(F("ERR TOO_LONG"));
      else if (len_) { line_[len_] = '\0'; handle(line_); }
      len_ = 0;
      overflow_ = false;
    } else if (len_ < UART_LINE_MAX) {
      line_[len_++] = c;
    } else {
      overflow_ = true;        // Drain to end of line, then reject
    }
  }
}

// Strict "HH:MM" parser.
bool Console::parseHHMM(const char *s, uint16_t &out) {
  if (!s || strlen(s) != 5 || s[2] != ':') return false;
  if (!isdigit(s[0]) || !isdigit(s[1]) || !isdigit(s[3]) || !isdigit(s[4])) return false;
  uint8_t h = (s[0] - '0') * 10 + (s[1] - '0');
  uint8_t m = (s[3] - '0') * 10 + (s[4] - '0');
  if (h > 23 || m > 59) return false;
  out = h * 60 + m;
  return true;
}

void Console::printStatus() {
  char t[6];
  Clock::format(clock_.minOfDay(), t);
  Serial.print(F("TIME ")); Serial.print(t);
  Serial.print(clock_.demo() ? F(" DEMO") : F(" REAL"));
  if (clock_.isQuiet()) Serial.print(F(" QUIET"));
  Serial.print(F(" | WASHER ")); Serial.print((const __FlashStringHelper *)Washer::stateName(washer_.state()));
  Serial.print(F(" cm=")); Serial.print(washer_.lastCm());
  Serial.print(washer_.sensorOk() ? F(" sensor=OK") : F(" sensor=FAULT"));
  WasherState s = washer_.state();
  if (s == W_SCHEDULED || s == W_WASHING || s == W_SPINNING) {
    Clock::format(washer_.startAt() % 1440, t); Serial.print(F(" start=")); Serial.print(t);
    Clock::format(washer_.readyAt() % 1440, t); Serial.print(F(" ready=")); Serial.print(t);
  }
  Serial.print(F(" | BASKET "));
  if (basket_.known()) { Serial.print(basket_.percent()); Serial.print('%'); }
  else Serial.print(F("--"));
  Serial.print(F(" cm=")); Serial.print(basket_.lastCm());
  Serial.print(F(" | TASKS 0x")); Serial.println(tasks_.active(), HEX);
  printDiag();
}

// --- Command dispatch --------------------------------------------------------

#define ERR(why) do { Serial.println(F("ERR " why)); return; } while (0)
#define OK()     do { Serial.println(F("OK")); return; } while (0)

void Console::handle(char *cmd) {
  for (char *p = cmd; *p; p++) *p = toupper(*p);
  char *w0 = strtok(cmd, " ");
  char *w1 = strtok(nullptr, " ");
  char *w2 = strtok(nullptr, " ");
  char *extra = strtok(nullptr, " ");
  if (!w0) return;
  if (extra) ERR("BAD_ARG");
  uint16_t m;

  if (!strcmp(w0, "HELP")) {
    Serial.println(F("TIME hh:mm | PRESET A|B hh:mm | PROG 1-3 | READY hh:mm|NOW | CANCEL"));
    Serial.println(F("STATUS | DIAG [RESET] | MOTION | DEMO ON|OFF | FAULT SENSOR | RESET"));
    Serial.println(F("CAL BASKET EMPTY|FULL | CAL WASHER EMPTY|LOADED | CAL SHOW | CAL RESET"));
  }
  else if (!strcmp(w0, "STATUS")) printStatus();
  else if (!strcmp(w0, "DIAG")) {
    if (w1 && (strcmp(w1, "RESET") || w2)) ERR("BAD_ARG");
    printDiag();
    if (w1) loopMaxUs_ = 0;
  }
  else if (!strcmp(w0, "MOTION")) {
    if (w1) ERR("BAD_ARG");
    halSimulatePresence();
    OK();
  }
  else if (!strcmp(w0, "TIME")) {
    if (!parseHHMM(w1, m) || w2) ERR("BAD_ARG");
    clock_.set(m); OK();
  }
  else if (!strcmp(w0, "PRESET")) {
    if (!w1 || w1[1] || (w1[0] != 'A' && w1[0] != 'B') || !parseHHMM(w2, m)) ERR("BAD_ARG");
    settings_.setPreset(w1[0] == 'B', m); OK();
  }
  else if (!strcmp(w0, "PROG")) {
    if (!w1 || w1[1] || w1[0] < '1' || !settings_.setProgram(w1[0] - '1')) ERR("BAD_ARG");
    OK();
  }
  else if (!strcmp(w0, "READY")) {
    uint32_t want;
    if (w1 && !strcmp(w1, "NOW")) want = 0;
    else if (parseHHMM(w1, m)) want = clock_.next(m);
    else ERR("BAD_ARG");
    if (!washer_.schedule(clock_.now(), want, settings_.program())) ERR("STATE");
    printStatus();
  }
  else if (!strcmp(w0, "CANCEL")) { if (!washer_.cancel()) ERR("STATE"); OK(); }
  else if (!strcmp(w0, "CAL")) {
    // CAL <SENSOR> <STATE> stores the current reading as that reference point.
    if (w1 && !strcmp(w1, "SHOW") && !w2) { printCal(); return; }
    if (w1 && !strcmp(w1, "RESET") && !w2) { settings_.resetCal(); applyCal(); printCal(); return; }
    if (!w1 || !w2) ERR("BAD_ARG");
    uint8_t which;
    int cm;
    if (!strcmp(w1, "BASKET") && !strcmp(w2, "EMPTY"))      { which = Settings::CAL_BASKET_EMPTY;  cm = basket_.lastCm(); }
    else if (!strcmp(w1, "BASKET") && !strcmp(w2, "FULL"))  { which = Settings::CAL_BASKET_FULL;   cm = basket_.lastCm(); }
    else if (!strcmp(w1, "WASHER") && !strcmp(w2, "EMPTY")) { which = Settings::CAL_WASHER_EMPTY;  cm = washer_.lastCm(); }
    else if (!strcmp(w1, "WASHER") && !strcmp(w2, "LOADED")){ which = Settings::CAL_WASHER_LOADED; cm = washer_.lastCm(); }
    else ERR("BAD_ARG");
    if (!settings_.setCal(which, cm)) ERR("NO_READING");
    applyCal();
    printCal();
  }
  else if (!strcmp(w0, "DEMO")) {
    if (w1 && !strcmp(w1, "ON")) clock_.setDemo(true);
    else if (w1 && !strcmp(w1, "OFF")) clock_.setDemo(false);
    else ERR("BAD_ARG");
    OK();
  }
  else if (!strcmp(w0, "FAULT")) { if (!w1 || strcmp(w1, "SENSOR")) ERR("BAD_ARG"); washer_.injectFault(true); OK(); }
  else if (!strcmp(w0, "RESET")) { washer_.injectFault(false); OK(); }
  else ERR("UNKNOWN");
}
