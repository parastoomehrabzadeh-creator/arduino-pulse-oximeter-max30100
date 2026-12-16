#pragma once
#include "Wire.h"
struct LiquidCrystal_I2C{ std::string r[2]={std::string(16,' '),std::string(16,' ')}; int c=0,w=0; int writes=0,fast=0,clears=0,over=0;
 LiquidCrystal_I2C(int,int,int){} void init(){} void backlight(){} void clear(){clears++;r[0]=r[1]=std::string(16,' ');}
 void setCursor(int x,int y){c=x;w=y;} void print(const char*s){writes++; if(Wire.clk>100000)fast++; for(;*s;s++){ if(c<16)r[w][c++]=*s; else over++; }} };
