/**
 * @file EEPROM.h
 * @brief EEPROM stub for host builds (always reads blank).
 */
#pragma once
struct EE { template<class T> void get(int, T&t){ memset(&t,0,sizeof t);} template<class T> void put(int, const T&){} };
static EE EEPROM;
