#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <cmath>
#include <functional>
struct __FlashStringHelper; 
#define F(s) ((const __FlashStringHelper*)(s))
#define strncpy_P strncpy
inline uint32_t T=0; inline std::function<void()> tick; 
inline uint32_t millis(){return T;}
inline void delay(uint32_t ms){ for(uint32_t i=0;i<ms;i++){T++; if(tick)tick();} }
struct Ser{ std::vector<std::string> L; std::string c; void begin(long){}
 void print(const __FlashStringHelper*s){c+=(const char*)s;} void print(int v){c+=std::to_string(v);}
 void println(const __FlashStringHelper*s){print(s);println();} void println(){L.push_back(c);c="";} };
inline Ser Serial;
// sensor hardware model
struct HW{ bool present=true; int mode=0; } ; inline HW hw;
