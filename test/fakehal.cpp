/**
 * @file fakehal.cpp
 * @brief HAL test double: inputs are set by the tests, outputs are recorded.
 */
#include "hal.h"
uint32_t g_ms=0; SerialC Serial;
int fBasket=45, fWasher=35; bool fGreen=false, fRed=false; int beeps=0;
std::string lcd[2];
bool pPresence=false, pButton=false; int pKey=-1;
void halInit(){}
int halReadBasketCm(){ return fBasket; }
int halReadWasherCm(){ return fWasher; }
void halStatusLeds(bool g,bool r){ fGreen=g; fRed=r; }
void halBeep(uint16_t,uint16_t){ beeps++; }
void halLcdLine(uint8_t row,const char*t){ lcd[row]=t; }
bool halIrRead(uint8_t &c){ if(pKey<0) return false; c=(uint8_t)pKey; pKey=-1; return true; }
void halSimulatePresence(){ pPresence=true; }
int halFreeRam(){ return 1024; }
bool halTakePresence(uint32_t &a){ a=g_ms; bool f=pPresence; pPresence=false; return f; }
bool halTakeButton(uint32_t &a){ a=g_ms*1000; bool f=pButton; pButton=false; return f; }
