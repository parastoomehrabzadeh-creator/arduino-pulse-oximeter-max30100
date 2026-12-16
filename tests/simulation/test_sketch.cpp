#include "Arduino.h"
#include "../../arduino/pulse_oximeter_lcd/pulse_oximeter_lcd.ino"
int ok=0,bad=0;
void ck(const char*n,bool b){ (b?ok:bad)++; printf("%s %s   [%s|%s]\n",b?"PASS":"FAIL",n,lcd.r[0].c_str(),lcd.r[1].c_str()); }
void run(uint32_t ms){ for(uint32_t i=0;i<ms;i++){ loop(); T++; if(tick)tick(); } }
bool has(const char*s){ return lcd.r[0].find(s)!=std::string::npos||lcd.r[1].find(s)!=std::string::npos; }
int main(){
 setup(); ck("prompt after start",has("Place finger")); ck("clock 100k after setup",Wire.clk==100000); ck("LED current set",pox.led==2);
 run(3000); ck("prompt stays with no beat",has("Place finger"));
 pox.beating=true; pox.hr=72.4; pox.sp=97; run(2500); ck("72 / 97 shown",has("HR:    72 bpm")&&has("SpO2:  97 %"));
 int w=lcd.writes; run(5000); ck("no rewrite when unchanged",lcd.writes==w);
 struct {float h;int s;const char*a,*b;} c[]={{0,0,"HR:    --","SpO2:  --"},{29.9f,98,"HR:    --","SpO2:  98"},{30,100,"HR:    30","SpO2: 100"},{220,1,"HR:   220","SpO2:   1"},{220.1f,101,"HR:    --","SpO2:  --"},{NAN,255,"HR:    --","SpO2:  --"},{INFINITY,50,"HR:    --","SpO2:  50"},{-5,50,"HR:    --","SpO2:  50"},{1e30f,50,"HR:    --","SpO2:  50"}};
 for(auto&x:c){ pox.hr=x.h;pox.sp=x.s;run(1500); char n[80];sprintf(n,"values %g/%d",x.h,x.s); ck(n,has(x.a)&&has(x.b)); ck("  serial agrees",(Serial.L.back().find("--")!=std::string::npos||Serial.L[Serial.L.size()-2].find("--")!=std::string::npos)==(std::string(x.a).find("--")!=std::string::npos||std::string(x.b).find("--")!=std::string::npos)); }
 pox.hr=72;pox.sp=97;run(2000); pox.beating=false; run(3500); ck("value kept <5s",has("HR:    72")); run(3000); ck("prompt back after 5s",has("Place finger"));
 pox.beating=true; run(2000); ck("value returns",has("HR:    72"));
 int f0=lcd.fast; hw.present=false; hw.mode=0; uint32_t t0=T; tick=[&]{ if(T==t0+10000)hw.present=true; if(T>t0+3000&&T<t0+3002) ck("error shown while unplugged",has("ERROR")); };
 run(1500); ck("resumed after long unplug",hw.mode==3); ck("clock 100k after reconnect",Wire.clk==100000); ck("no LCD write above 100k during error",lcd.fast==f0); printf("   fast LCD writes: %d\n",lcd.fast-f0);
 tick=nullptr; run(3000); ck("values back after reconnect",has("HR:    72"));
 // brief power glitch between two 1 s checks: sensor registers reset, device answers again
 hw.mode=0; run(60000); ck("recovers from short power glitch within 60 s",has("HR:    72"));
 // millis rollover
 hw.mode=3; T=0xFFFFFFFFu-3000; lastReportTime=T; lastBeatTime=T; pox.nb=0; run(2000); pox.nb=0; T=0xFFFFFFF0u; lastReportTime=T;lastBeatTime=T; beatSeen=true; for(int i=0;i<3000;i++){ if(T==5)pox.nb=0; loop();T++; } ck("millis rollover",has("HR:    72"));
 ck("lcd text never exceeds 16 cols",lcd.over==0); ck("lcd.clear once",lcd.clears==1);
 printf("\n%d passed, %d failed\n",ok,bad); return bad?1:0; }
