#pragma once
#include "Arduino.h"
struct TW{ uint32_t clk=100000,to=0; bool flag=false; uint8_t a=0; void begin(){clk=100000;} void setClock(uint32_t c){clk=c;}
 void setWireTimeout(uint32_t t,bool){to=t;} bool getWireTimeoutFlag(){return flag;} void clearWireTimeoutFlag(){flag=false;}
 void beginTransmission(uint8_t x){a=x;} size_t write(uint8_t){return 1;} uint8_t endTransmission(bool=true){return (a==0x57&&!hw.present)?2:0;}
 uint8_t requestFrom(uint8_t,uint8_t){return 1;} int read(){return hw.mode;} };
inline TW Wire;
