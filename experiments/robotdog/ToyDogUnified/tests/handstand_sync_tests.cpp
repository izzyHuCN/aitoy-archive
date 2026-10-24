#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include "../src/actions/HandstandAction.h"
#include "handstand_sync_reference.h"

static int runs=0;
static void check(uint32_t base,bool wrap,bool rightAhead,char speed) {
  Hardware h; WiFi.mode(WIFI_OFF); h.begin(); h.allowMotion(true); testNow=base;
  const int initial[4]={wrap?100:1881,wrap?4000:2793,2510,3020}; const int head[2]={1,-1};
  int knee[2],rise[2]; uint32_t elapsed=0;
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,initial[i]);
  for(int i=0;i<2;++i) { knee[i]=AdcMath::normalizeADC(initial[i]-head[i]*800); rise[i]=AdcMath::normalizeADC(knee[i]+head[i]*720); }
  HandstandAction a(h); a.adjustSpeed(speed); assert(a.validate()); a.begin(base);
  auto tick=[&](int left,int right,bool validLeft=true,bool validRight=true) {
    h.filter.acceptFilteredADC(0,AdcMath::normalizeADC(left)); h.filter.acceptFilteredADC(1,AdcMath::normalizeADC(right));
    h.data.adcCandidateAcceptedThisTick[0]=validLeft; h.data.adcCandidateAcceptedThisTick[1]=validRight;
    elapsed+=10; testNow=base+elapsed; a.update(testNow,10); assert(!a.isFault()); Console.flushBudget();
  };
  const int ahead=rightAhead?1:0,slow=ahead^1;
  int pos[2]={initial[0],initial[1]};
  pos[ahead]=initial[ahead]-head[ahead]*180; tick(pos[0],pos[1]);
  assert(h.data.adcCommand[ahead]==0 && h.data.adcCommand[slow]*(-head[slow])>0);
  pos[slow]=initial[slow]-head[slow]*150; tick(pos[0],pos[1]);
  assert(h.data.adcCommand[ahead]*(-head[ahead])>0);
  // A missing peer must stop both front movements; rear holding continues.
  tick(pos[0],pos[1],ahead!=0,ahead!=1);
  assert(h.data.adcCommand[0]==0 && h.data.adcCommand[1]==0);
  while(std::string(a.phase())=="POUNCE") tick(knee[0],knee[1]);
  assert(std::string(a.phase())=="PAUSE");
  // Unequal sag during PAUSE must not shift either RISE target.
  while(std::string(a.phase())=="PAUSE") tick(knee[0]-head[0]*90,knee[1]+head[1]*30);
  assert(std::string(a.phase())=="RISE");
  pos[0]=knee[0]+head[0]*200; pos[1]=knee[1]+head[1]*200;
  pos[ahead]+=head[ahead]*180; tick(pos[0],pos[1]);
  assert(h.data.adcCommand[ahead]==0 && h.data.adcCommand[slow]*head[slow]>0);
  pos[slow]+=head[slow]*150; tick(pos[0],pos[1]);
  assert(h.data.adcCommand[ahead]*head[ahead]>0);
  // Both final targets are fixed at initial +/-(-800+720), despite sag.
  for(int n=0;n<15;++n) tick(rise[0],rise[1]);
  assert(h.data.adcCommand[0]==0 && h.data.adcCommand[1]==0);
  while(std::string(a.phase())=="RISE") tick(rise[0],rise[1]);
  assert(std::string(a.phase())=="WAVE");
  for(int n=0;n<15;++n) tick(rise[0],rise[1]);
  assert(h.data.adcCommand[0]==0 && h.data.adcCommand[1]==0);
  a.cancel(); for(int i=0;i<4;++i) assert(h.data.adcCommand[i]==0);
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(initial[i]+40));
  a.begin(testNow); assert(std::string(a.phase())=="POUNCE"); a.cancel(); ++runs;
}
template<class Action> static float plant(char speed,bool rightSlow) {
  Hardware h; WiFi.mode(WIFI_OFF); h.begin(); h.allowMotion(true); testNow=0;
  const int initial[4]={1881,2793,2510,3020}; const int head[2]={1,-1};
  float position[2]={},velocity[2]={},gap=0;
  for(int i=0;i<4;++i) h.filter.acceptFilteredADC(i,initial[i]);
  Action a(h); a.adjustSpeed(speed); a.begin(0);
  for(uint32_t t=10;t<6000 && std::string(a.phase())!="WAVE";t+=10) {
    const std::string phase=a.phase();
    for(int i=0;i<2;++i) {
      const float rate=(i==(rightSlow?1:0))?0.65f:1.0f;
      const float desired=float(h.data.adcCommand[i])*4500.0f/255*rate;
      velocity[i]+=(desired-velocity[i])*10.0f/30;
      position[i]+=velocity[i]*0.01f;
      h.filter.acceptFilteredADC(i,AdcMath::normalizeADC(initial[i]+int(lroundf(position[i]))));
    }
    if(phase=="POUNCE" || phase=="RISE") gap=std::max(gap,std::fabs(position[0]*head[0]-position[1]*head[1]));
    testNow=t; a.update(t,10); assert(!a.isFault()); Console.flushBudget();
  }
  assert(std::string(a.phase())=="WAVE"); ++runs; return gap;
}
int main() {
  for(uint32_t base:{0U,0xfffffc18U}) for(bool wrap:{false,true}) for(bool rightAhead:{false,true})
    for(char speed:{'1','2','3'}) check(base,wrap,rightAhead,speed);
  float worst=0;
  for(char speed:{'1','2','3'}) for(bool rightSlow:{false,true}) {
    const float oldGap=plant<HandstandBeforeSync>(speed,rightSlow);
    const float newGap=plant<HandstandAction>(speed,rightSlow);
    std::cout<<"Model speed="<<speed<<" rightSlow="<<rightSlow<<" gap before/after="<<oldGap<<"/"<<newGap<<" ADC\n";
    assert(newGap<oldGap*0.8f && newGap<160); worst=std::max(worst,newGap);
  }
  std::cout<<"PASS: "<<runs<<" handstand sync runs: either leg leading is braked, catch-up resumes, missing peer stops pair, fixed kneel/rise support targets despite unequal sag, ADC/millis wrap, speeds and restart; motor model worst gap="<<worst<<" ADC\n";
}
