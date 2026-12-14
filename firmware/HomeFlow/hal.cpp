/**
 * @file hal.cpp
 * @brief Hardware abstraction layer implementation.
 */
#include "hal.h"
#include "config.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// tone() owns Timer2; move IRremote to Timer1 to avoid the conflict.
#define IR_USE_AVR_TIMER1
#include <IRremote.hpp>

static LiquidCrystal_I2C lcd(LCD_I2C_ADDR, 16, 2);
static char lcdCache[2][17];

// State shared with ISRs. Multi-byte values are copied with interrupts
// disabled (see halTake*), since volatile does not imply atomicity on AVR.
static volatile bool     sPresence     = false;
static volatile uint32_t sPresenceMs   = 0;
static volatile bool     sButton       = false;
static volatile uint32_t sButtonUs     = 0;
static volatile uint32_t sButtonLastMs = 0;

static void isrPresence() {
  sPresenceMs = millis();
  sPresence = true;
}

static void isrButton() {
  uint32_t now = millis();
  if (now - sButtonLastMs < BTN_DEBOUNCE_MS) return;
  sButtonLastMs = now;
  sButtonUs = micros();
  sButton = true;
}

void halInit() {
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_BASKET_TRIG, OUTPUT);
  pinMode(PIN_BASKET_ECHO, INPUT);
  pinMode(PIN_WASHER_TRIG, OUTPUT);
  pinMode(PIN_WASHER_ECHO, INPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  attachInterrupt(digitalPinToInterrupt(PIN_PIR), isrPresence, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_BUTTON), isrButton, FALLING);

  lcd.init();
  lcd.backlight();
  Wire.setClock(400000);
  memset(lcdCache, 0, sizeof(lcdCache));

  IrReceiver.begin(PIN_IR);
}

// --- Ultrasonic ranging (HC-SR04) -------------------------------------------

static int readCm(uint8_t trig, uint8_t echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);
  unsigned long us = pulseIn(echo, HIGH, ECHO_TIMEOUT_US);
  if (us == 0) return -1;
  int cm = (int)((us + 29) / 58);                 // Round-trip time to cm, rounded
  if (cm < DIST_MIN_CM || cm > DIST_MAX_CM) return -1;
  return cm;
}

// Median of SONAR_SAMPLES pings; invalid pings are discarded.
static int readMedianCm(uint8_t trig, uint8_t echo) {
  int v[SONAR_SAMPLES];
  uint8_t n = 0;
  for (uint8_t i = 0; i < SONAR_SAMPLES; i++) {
    int cm = readCm(trig, echo);
    if (cm >= 0) {
      uint8_t j = n++;
      while (j > 0 && v[j - 1] > cm) { v[j] = v[j - 1]; j--; }
      v[j] = cm;
    }
    delay(10);                                    // Let residual echoes decay
  }
  return n ? v[n / 2] : -1;
}

int halReadBasketCm() { return readMedianCm(PIN_BASKET_TRIG, PIN_BASKET_ECHO); }
int halReadWasherCm() { return readMedianCm(PIN_WASHER_TRIG, PIN_WASHER_ECHO); }

// --- Status LEDs -------------------------------------------------------------

// Both LEDs share PORTB with the buzzer pin (PB5), which tone() toggles from
// an ISR, so the read-modify-write is done atomically.
void halStatusLeds(bool green, bool red) {
  uint8_t sreg = SREG;
  cli();
  uint8_t v = PORTB & (uint8_t)~(_BV(PB3) | _BV(PB4));
  if (green) v |= _BV(PB3);
  if (red)   v |= _BV(PB4);
  PORTB = v;
  SREG = sreg;
}

void halBeep(uint16_t freqHz, uint16_t ms) { tone(PIN_BUZZER, freqHz, ms); }

// --- LCD ---------------------------------------------------------------------

void halLcdLine(uint8_t row, const char *text) {
  if (row > 1) return;
  char buf[17];
  uint8_t i = 0;
  for (; i < 16 && text[i]; i++) buf[i] = text[i];
  for (; i < 16; i++) buf[i] = ' ';
  buf[16] = '\0';
  if (strcmp(buf, lcdCache[row]) == 0) return;   // Skip redundant I2C traffic
  lcd.setCursor(0, row);
  lcd.print(buf);
  strcpy(lcdCache[row], buf);
}

// --- IR remote ---------------------------------------------------------------

bool halIrRead(uint8_t &key) {
  if (!IrReceiver.decode()) return false;
  bool repeat = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;
  key = (uint8_t)IrReceiver.decodedIRData.command;
  IrReceiver.resume();
  return !repeat;
}

// --- Diagnostics -------------------------------------------------------------

void halSimulatePresence() {
  noInterrupts();
  sPresenceMs = millis();
  sPresence = true;
  interrupts();
}

extern char __heap_start;
extern char *__brkval;

int halFreeRam() {
  char top;
  return (int)(&top - (__brkval ? __brkval : &__heap_start));
}

// --- ISR event hand-off ------------------------------------------------------

bool halTakePresence(uint32_t &atMs) {
  noInterrupts();
  bool f = sPresence;
  atMs = sPresenceMs;
  sPresence = false;
  interrupts();
  return f;
}

bool halTakeButton(uint32_t &atUs) {
  noInterrupts();
  bool f = sButton;
  atUs = sButtonUs;
  sButton = false;
  interrupts();
  return f;
}
