/**
 * @file config.h
 * @brief Compile-time configuration: pin map, sensor thresholds, timing and
 *        remote-control key codes. All tunable values live here.
 */
#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------------------
// Pin map (Arduino Uno)
// ---------------------------------------------------------------------------
constexpr uint8_t PIN_PIR         = 2;    // PIR motion sensor (INT0)
constexpr uint8_t PIN_BUTTON      = 3;    // Acknowledge button (INT1, active low)
constexpr uint8_t PIN_IR          = 4;    // IR receiver
constexpr uint8_t PIN_BASKET_TRIG = 7;
constexpr uint8_t PIN_BASKET_ECHO = 8;
constexpr uint8_t PIN_WASHER_TRIG = 9;
constexpr uint8_t PIN_WASHER_ECHO = 10;
constexpr uint8_t PIN_LED_GREEN   = 11;   // PB3, driven via PORTB
constexpr uint8_t PIN_LED_RED     = 12;   // PB4, driven via PORTB
constexpr uint8_t PIN_BUZZER      = 13;   // Passive buzzer
constexpr uint8_t LCD_I2C_ADDR    = 0x27; // 0x3F on some backpacks

// ---------------------------------------------------------------------------
// Ultrasonic sensing (cm). Factory defaults; runtime calibration via the
// serial CAL commands is persisted to EEPROM and takes precedence.
// ---------------------------------------------------------------------------
constexpr int BASKET_EMPTY_CM          = 11;  // Reading at 0 % fill
constexpr int BASKET_TOP_CM            = 4;   // Reading at 100 % fill
constexpr uint8_t BASKET_FULL_PCT      = 70;  // "Full" threshold
constexpr uint8_t BASKET_RELEASE_PCT   = 50;  // Hysteresis release threshold
constexpr uint8_t BASKET_CONFIRM_SAMPLES = 3;  // Consecutive full readings required
                                              // (rejects transient obstructions, e.g. a hand)
constexpr int WASHER_EMPTY_CM          = 8;
constexpr int WASHER_LOADED_CM         = 5;   // Load detected at the midpoint
constexpr int DIST_MIN_CM              = 2;
constexpr int DIST_MAX_CM              = 200;
constexpr unsigned long ECHO_TIMEOUT_US = 12000UL;
constexpr uint8_t SONAR_SAMPLES     = 3;  // Median filter window
constexpr uint8_t SENSOR_FAIL_LIMIT = 3;  // Consecutive invalid reads -> fault
constexpr uint8_t SENSOR_OK_LIMIT   = 3;  // Consecutive valid reads   -> recovery

// ---------------------------------------------------------------------------
// Wash programs (minutes)
// ---------------------------------------------------------------------------
constexpr uint8_t  PROGRAM_COUNT = 3;
constexpr uint16_t PROGRAM_MIN[PROGRAM_COUNT] = {30, 90, 120};  // Short, Normal, Long
constexpr uint16_t SPIN_MIN       = 10;   // Final spin phase of every program

// ---------------------------------------------------------------------------
// Household policy (minute of day)
// ---------------------------------------------------------------------------
constexpr uint16_t EVENING_CHECK_MIN   = 22 * 60;
constexpr uint8_t  EVENING_MIN_FILL    = 30;       // Minimum fill (%) for the evening prompt
constexpr uint16_t QUIET_START_MIN     = 23 * 60;
constexpr uint16_t QUIET_END_MIN       = 7 * 60;
constexpr uint16_t PRESENCE_WINDOW_MIN = 10;       // Motion within this window = occupied
constexpr uint16_t URGENT_REPEAT_MIN   = 10;
constexpr uint16_t SNOOZE_MIN          = 60;
constexpr uint8_t  SNOOZE_MAX          = 3;

// ---------------------------------------------------------------------------
// Audio
// ---------------------------------------------------------------------------
constexpr uint16_t BEEP_GENTLE_HZ = 1200;
constexpr uint16_t BEEP_GENTLE_MS = 80;
constexpr uint16_t BEEP_URGENT_HZ = 2000;  // Played three times
constexpr uint16_t BEEP_URGENT_MS = 150;

// ---------------------------------------------------------------------------
// Scheduler periods and UI timeouts (real milliseconds)
// ---------------------------------------------------------------------------
constexpr unsigned long PERIOD_BASKET_MS  = 1000;
constexpr unsigned long PERIOD_WASHER_MS  = 500;
constexpr unsigned long PERIOD_LCD_MS     = 250;
constexpr unsigned long PERIOD_BLINK_MS   = 250;    // 2 Hz urgent blink
constexpr unsigned long BTN_DEBOUNCE_MS   = 50;
constexpr unsigned long TASKS_VIEW_MS     = 8000;
constexpr unsigned long TASKS_PAGE_MS     = 2000;
constexpr unsigned long MESSAGE_MS        = 5000;
constexpr unsigned long EDITOR_TIMEOUT_MS = 60000;   // 1 min of inactivity

// ---------------------------------------------------------------------------
// Demo mode: the simulated clock runs DEMO_SPEED times faster (1 s = 1 min)
// ---------------------------------------------------------------------------
constexpr uint16_t DEMO_SPEED     = 60;
constexpr bool     DEMO_DEFAULT   = true;
constexpr uint16_t START_TIME_MIN = 18 * 60;

// ---------------------------------------------------------------------------
// IR remote (NEC command codes). Unlisted keys are ignored.
// Define HOMEFLOW_WOKWI_REMOTE to use the Wokwi simulator's remote.
// ---------------------------------------------------------------------------
// #define HOMEFLOW_WOKWI_REMOTE
#ifndef HOMEFLOW_WOKWI_REMOTE
constexpr uint8_t KEY_PLAY  = 21;  // Open editor / confirm / "yes"
constexpr uint8_t KEY_PREV  = 7;   // Preset A (07:00)
constexpr uint8_t KEY_NEXT  = 9;   // Preset B (18:00)
constexpr uint8_t KEY_MENU  = 71;  // Cycle wash program
constexpr uint8_t KEY_C     = 13;  // Cancel / back / "no"
constexpr uint8_t KEY_MINUS = 25;  // Snooze alerts
constexpr uint8_t KEY_DIGIT[10] = {22, 12, 24, 94, 8, 28, 90, 66, 82, 74};
#else
constexpr uint8_t KEY_PLAY  = 168;
constexpr uint8_t KEY_PREV  = 224;
constexpr uint8_t KEY_NEXT  = 144;
constexpr uint8_t KEY_MENU  = 226;
constexpr uint8_t KEY_C     = 176;
constexpr uint8_t KEY_MINUS = 152;
constexpr uint8_t KEY_DIGIT[10] = {104, 48, 24, 122, 16, 56, 90, 66, 74, 82};
#endif

// ---------------------------------------------------------------------------
// Serial console
// ---------------------------------------------------------------------------
constexpr unsigned long UART_BAUD = 115200;
constexpr uint8_t UART_LINE_MAX   = 32;
