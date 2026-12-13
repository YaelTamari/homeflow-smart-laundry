/**
 * @file Arduino.h
 * @brief Minimal Arduino core stub for host builds.
 */
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <ctype.h>
#include <string>
typedef const char *PGM_P;
#define PSTR(s) (s)
class __FlashStringHelper;
#define F(s) ((const __FlashStringHelper *)(s))
#define strncpy_P strncpy
#define strcpy_P strcpy
inline int snprintf_P(char *b, size_t n, const char *f, ...) {  // %S (Flash string) -> %s
  std::string g(f); for (size_t i = 0; i + 1 < g.size(); i++) if (g[i]=='%' && g[i+1]=='S') g[i+1]='s';
  va_list a; va_start(a, f); int r = vsnprintf(b, n, g.c_str(), a); va_end(a); return r; }
#define constrain(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))
#define HEX 16
extern uint32_t g_ms;
inline uint32_t millis(){ return g_ms; }
inline uint32_t micros(){ return g_ms*1000; }
struct SerialC {
  std::string in; size_t pos=0;
  void begin(unsigned long){}
  int available(){ return pos<in.size(); }
  int read(){ return in[pos++]; }
  void print(const char*s){ fputs(s,stdout);} void print(const __FlashStringHelper*s){ fputs((const char*)s,stdout);}
  void print(char c){ putchar(c);} void print(int v){ printf("%d",v);} void print(unsigned v){printf("%u",v);}
  void print(long v){printf("%ld",v);} void print(unsigned long v){printf("%lu",v);}
  void print(unsigned v,int){printf("%X",v);} void print(uint8_t v,int){printf("%X",v);}
  template<class T> void println(T v){ print(v); putchar('\n'); }
  template<class T> void println(T v,int b){ print(v,b); putchar('\n'); }
  void println(){ putchar('\n'); }
};
extern SerialC Serial;
