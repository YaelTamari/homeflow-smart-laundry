/**
 * @file hal.h
 * @brief Hardware abstraction layer. The only module that touches pins,
 *        registers, interrupts and third-party drivers.
 */
#pragma once
#include <Arduino.h>

void halInit();

// Inputs
int  halReadBasketCm();               // Distance in cm, or -1 if invalid
int  halReadWasherCm();
bool halIrRead(uint8_t &key);         // New (non-repeat) IR command available
bool halTakePresence(uint32_t &atMs); // Pending PIR event, cleared on read
bool halTakeButton(uint32_t &atUs);   // Pending debounced button press, cleared on read

// Diagnostics
void halSimulatePresence();           // Inject a PIR event (serial test hook)
int  halFreeRam();                    // Bytes between heap and stack

// Outputs
void halStatusLeds(bool green, bool red);
void halBeep(uint16_t freqHz, uint16_t ms);       // Non-blocking
void halLcdLine(uint8_t row, const char *text);   // 16-char row, write-through cache
