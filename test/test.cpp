/**
 * @file test.cpp
 * @brief Host-side scenario tests. The production firmware runs unmodified
 *        against hardware fakes (fakehal.cpp) and an accelerated clock.
 */
#define B(p) (BASKET_EMPTY_CM - (p) * (BASKET_EMPTY_CM - BASKET_TOP_CM) / 100)
#define W_IN  (WASHER_LOADED_CM)
#define W_OUT (WASHER_EMPTY_CM + 1)
#include "config.h"
#include "hal.h"
#include "clock.h"
#include "washer.h"
#include "tasks.h"
#include <cassert>
extern int fBasket,fWasher,beeps; extern bool fGreen,fRed,pPresence,pButton; extern int pKey; extern std::string lcd[2];
extern Clock homeClock; extern Washer washer; extern Tasks tasks; extern Basket basket;
void setup(); void loop();
void run(uint32_t ms){ for(uint32_t i=0;i<ms;i+=10){ g_ms+=10; loop(); } }
void runTo(int h,int m){ while(homeClock.minOfDay()!=h*60+m) run(100); }
void key(int k){ pKey=k; run(50); }
void cmd(const char*s){ Serial.in+=s; Serial.in+="\n"; run(50); }
void showLcd(){ printf("  LCD: [%s] [%s]\n",lcd[0].c_str(),lcd[1].c_str()); }
static int fails=0;
#define CHECK(c) do{ if(!(c)){ printf("  FAIL line %d: %s\n",__LINE__,#c); fails++; } else printf("  ok: %s\n",#c);}while(0)
int main(){
  setup(); run(2000);
  printf("--- 1 idle: green LED\n");
  CHECK(tasks.active()==0 && fGreen && !fRed);

  printf("--- 2 basket full while nobody is home -> red, beep only when someone arrives\n");
  fBasket=B(100); int b0=beeps; run(3500);
  CHECK(tasks.has(T_BASKET_FULL)); CHECK(fRed && !fGreen); CHECK(beeps==b0);
  pPresence=true; run(600); CHECK(beeps-b0==1); showLcd();          // one gentle beep
  CHECK(lcd[0].find("Basket is full!")==0 && lcd[1].find("Load washer")==0);
  int b1=beeps; pPresence=true; run(600); CHECK(beeps==b1);   // still home: no second beep

  printf("--- 3 laundry goes into the washer\n");
  fWasher=W_IN; run(1500);
  CHECK(washer.state()==W_LOADED); CHECK(!tasks.has(T_BASKET_FULL)); CHECK(fGreen);

  printf("--- 4 remote: PLAY, type 0700, PLAY\n");
  key(KEY_PLAY); key(KEY_DIGIT[0]); key(KEY_DIGIT[7]); key(KEY_DIGIT[0]); key(KEY_DIGIT[0]);
  run(300); showLcd(); key(KEY_PLAY); run(300); showLcd();
  CHECK(washer.state()==W_SCHEDULED); CHECK(washer.readyAt()%1440==7*60); CHECK(washer.startAt()%1440==5*60+30);

  printf("--- 5 night: start 05:30, spin 06:50, done 07:00\n");
  runTo(5,29); CHECK(washer.state()==W_SCHEDULED);
  runTo(5,31); CHECK(washer.state()==W_WASHING);
  runTo(6,51); CHECK(washer.state()==W_SPINNING);
  runTo(7,1);  CHECK(washer.state()==W_DONE); CHECK(tasks.urgent());
  bool on=false,off=false; for(int i=0;i<20;i++){ run(100); if(fRed) on=true; else off=true; }
  CHECK(on && off);                                            // blinking red
  b0=beeps; pPresence=true; run(1000); CHECK(beeps-b0==3);     // wake up: 3 urgent beeps

  printf("--- 6 laundry taken out\n");
  runTo(7,12); fWasher=W_OUT; fBasket=B(0); run(1500);
  CHECK(washer.state()==W_EMPTY); CHECK(tasks.active()==0 && fGreen); CHECK(washer.lastWetMinutes()>=10);

  printf("--- 7 serial input validation\n");
  cmd("READY 25:99"); cmd("TIME 7"); cmd("HELLO"); cmd("PRESET C 06:45"); cmd("PROG 9");
  cmd("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"); cmd("PRESET B 17:30"); cmd("STATUS");

  printf("--- 8 sensor fault and recovery\n");
  cmd("FAULT SENSOR"); run(2000); CHECK(!washer.sensorOk()); CHECK(tasks.has(T_SENSOR));
  cmd("RESET"); run(2000); CHECK(washer.sensorOk()); CHECK(!tasks.has(T_SENSOR));

  printf("--- 9 22:00 question, answer no -> closed, no morning reminder\n");
  fBasket=B(57); run(1500);
  runTo(22,1); CHECK(tasks.has(T_EVENING_ASK)); CHECK(fRed);
  key(KEY_C); run(200); CHECK(!tasks.has(T_EVENING_ASK)); CHECK(tasks.active()==0 && fGreen);
  printf("--- 10 quiet hours: motion at night shows the screen but never beeps\n");
  fBasket=B(100); run(3500); CHECK(tasks.has(T_BASKET_FULL));
  runTo(2,0); b0=beeps; pPresence=true; run(600); CHECK(beeps==b0);
  runTo(7,30); b0=beeps; pPresence=true; run(600); CHECK(beeps>b0);   // morning: red + beep

  printf("--- 11 a ready time that is too early moves to the earliest possible\n");
  fWasher=W_IN; run(1500); CHECK(washer.state()==W_LOADED);
  uint16_t now=homeClock.minOfDay(); char buf[32];
  snprintf(buf,32,"READY %02d:%02d",(now+10)/60%24,(now+10)%60); cmd(buf);
  CHECK(washer.readyAt()==washer.startAt()+90);

  printf("--- 12 basket threshold is 70%% (hysteresis down to 50%%)\n");
  while(washer.state()!=W_DONE) run(1000);                   // Let the previous cycle finish
  fWasher=W_OUT; run(1500); CHECK(washer.state()==W_EMPTY);
  fBasket=B(0); run(1500); fBasket=B(55); run(1500); CHECK(!tasks.has(T_BASKET_FULL));  // under 70%
  fBasket=B(100); run(3500); CHECK(tasks.has(T_BASKET_FULL));   // full
  fBasket=B(60); run(1500); CHECK(tasks.has(T_BASKET_FULL));    // 50-70%: still full (hysteresis)
  fBasket=B(40); run(1500); CHECK(!tasks.has(T_BASKET_FULL));   // under 50%: not full

  printf("--- 13 remote: NEXT = 18:00, MENU = program, unused keys ignored\n");
  fWasher=W_IN; run(1500); CHECK(washer.state()==W_LOADED);
  cmd("PRESET B 18:00"); key(KEY_NEXT); key(34); key(162); key(KEY_MENU); key(KEY_MENU); run(300); showLcd();  // 34, 162: unmapped keys
  key(KEY_PLAY); run(300); showLcd();
  CHECK(washer.state()==W_SCHEDULED); CHECK(washer.readyAt()%1440==18*60); CHECK(washer.readyAt()-washer.startAt()==30);
  key(KEY_C); run(300); CHECK(washer.state()==W_LOADED);

  printf("--- 14 calibration with CAL commands (saved readings)\n");
  fWasher=W_OUT; run(1500); CHECK(washer.state()==W_EMPTY);
  fBasket=20; run(1500); cmd("CAL BASKET EMPTY");
  fBasket=10; run(1500); cmd("CAL BASKET FULL");
  CHECK(basket.emptyCm()==20 && basket.fullCm()==10);
  fBasket=12; run(3500); CHECK(basket.percent()==80); CHECK(tasks.has(T_BASKET_FULL));
  fBasket=19; run(1500); CHECK(basket.percent()==10); CHECK(!tasks.has(T_BASKET_FULL));
  fWasher=6; run(1500); cmd("CAL WASHER EMPTY");
  fWasher=3; run(1500); cmd("CAL WASHER LOADED");
  CHECK(washer.emptyCm()==6 && washer.loadedCm()==3);
  fWasher=4; run(1500); CHECK(washer.state()==W_LOADED);     // 4 < middle 4.5
  fWasher=5; run(1500); CHECK(washer.state()==W_EMPTY);      // 5 > middle 4.5
  cmd("CAL RESET"); CHECK(basket.emptyCm()==BASKET_EMPTY_CM && washer.emptyCm()==WASHER_EMPTY_CM);
  cmd("CAL BASKET"); cmd("CAL SHOW");

  printf("--- 15 a hand over the basket is not a full basket\n");
  cmd("CAL RESET"); fWasher=W_OUT; fBasket=B(0); run(3500);
  CHECK(washer.state()==W_EMPTY && !tasks.has(T_BASKET_FULL));
  fBasket=B(100); run(1000); fBasket=B(0); run(3000);          // brief obstruction
  CHECK(!basket.full()); CHECK(!tasks.has(T_BASKET_FULL)); CHECK(fGreen && !fRed);
  fBasket=B(100); run(2000); fBasket=B(0); run(1000); fBasket=B(100); run(2000);   // streak broken
  CHECK(!tasks.has(T_BASKET_FULL));
  fBasket=B(100); run(3500);                                    // sustained: real laundry
  CHECK(tasks.has(T_BASKET_FULL)); CHECK(fRed);
  fBasket=B(0); run(1500); CHECK(!tasks.has(T_BASKET_FULL));

  printf("--- 16 MOTION command simulates the PIR sensor\n");
  cmd("TIME 12:00"); fBasket=B(100); run(3500); CHECK(tasks.has(T_BASKET_FULL));
  run(11000);                                                    // nobody home for 11 min
  b0=beeps; cmd("MOTION"); run(600); showLcd();
  CHECK(beeps-b0==1); CHECK(lcd[0].find("Basket is full!")==0);
  Serial.out.clear(); cmd("MOTION now"); CHECK(Serial.out.find("ERR BAD_ARG")!=std::string::npos);
  fBasket=B(0); run(1500);

  printf("--- 17 DIAG reports loop time and free RAM\n");
  Serial.out.clear(); cmd("DIAG");
  CHECK(Serial.out.find("DIAG loop_max_us=")!=std::string::npos && Serial.out.find("free_ram=1024")!=std::string::npos);
  Serial.out.clear(); cmd("STATUS"); CHECK(Serial.out.find("DIAG loop_max_us=")!=std::string::npos);
  Serial.out.clear(); cmd("DIAG RESET"); CHECK(Serial.out.find("DIAG")==0);
  Serial.out.clear(); cmd("DIAG FOO"); CHECK(Serial.out.find("ERR BAD_ARG")!=std::string::npos);

  if(fails){ printf("%d FAILED\n",fails); return 1; }
  printf("ALL TESTS PASSED\n"); return 0;
}
