#pragma once
#include "Wire.h"
#define MAX30100_I2C_ADDRESS 0x57
#define MAX30100_REG_MODE_CONFIGURATION 0x06
enum {MAX30100_MODE_SPO2_HR=3,MAX30100_LED_CURR_7_6MA=2};
struct PulseOximeter{ void(*cb)()=nullptr; float hr=0; uint8_t sp=0; int upd=0,begins=0; uint32_t last=0; int gap=0; bool beating=false; uint32_t nb=0; int led=0;
 // mirrors library order: Wire.begin, 400 kHz, then part-id check
 bool begin(){begins++;Wire.begin();Wire.setClock(400000); if(!hw.present)return false; hw.mode=3; led=0; return true;}
 void setIRLedCurrent(int c){led=c;} void setOnBeatDetectedCallback(void(*f)()){cb=f;}
 float getHeartRate(){return hr;} uint8_t getSpO2(){return sp;}
 void update(){upd++; if(hw.present&&hw.mode==3&&beating&&T>=nb){nb=T+800; if(cb)cb();}} };
