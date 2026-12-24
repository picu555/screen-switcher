#include "../src/core.h"
#include <cstdio>
#include <cwctype>
static int bad=0,n=0;
#define OK(x) do{n++; if(!(x)){bad++;printf("FAIL line %d: %s\n",__LINE__,#x);}}while(0)
int main(){
  OK(setupOf(1,0,0)==MON);OK(setupOf(0,1,1)==TVO);OK(setupOf(1,1,0)==BOTH_MON);OK(setupOf(1,1,1)==BOTH_TV);OK(setupOf(0,0,0)==UNKNOWN);
  OK(wants(MON,MONITOR)&&!wants(MON,TV)&&wants(TVO,TV)&&!wants(TVO,MONITOR)&&wants(BOTH_TV,MONITOR)&&wants(BOTH_MON,TV));
  Config c; c.tvKey="k=1"; c.path[1]=L"\\\\?\\DISPLAY#GSM#é"; c.hz[0]=120; c.hk[2]={5,0x70}; c.last[1].hdr=true; c.startup=false; c.label=false; c.labelOff=-40;
  Config d=loadConfig(saveConfig(c)); OK(d.tvKey=="k=1");OK(d.path[1]==c.path[1]);OK(d.hz[0]==120);OK(d.hk[2]==c.hk[2]);OK(d.last[1].hdr);OK(!d.startup);OK(!d.label&&d.labelOff==-40);OK(loadConfig("hz0=0\n").label);OK(!d.firstRun);
  OK(loadConfig("").firstRun); OK(loadConfig("garbage\n==\nhotkey0=zz").hk[0]==Config().hk[0]);
  Target m{L"A",L"Example 34",false},t{L"B",L"LG TV SSCR2",true}; int o[2];
  {Config k;classify({t,m},k,o);OK(o[MONITOR]==1&&o[TV]==0&&k.path[TV]==L"B");classify({m},k,o);OK(o[MONITOR]==0&&o[TV]==-1&&k.path[TV]==L"B");}
  {Config k;classify({m},k,o);OK(o[MONITOR]==0&&o[TV]<0);classify({t},k,o);OK(o[TV]==0&&o[MONITOR]<0);}
  {Config k;k.path[0]=L"B";k.path[1]=L"A";classify({t,m},k,o);OK(o[MONITOR]==0&&o[TV]==1);} // swapped by the user
  {Config k;k.path[0]=L"A";k.path[1]=L"B";Target t2=t;t2.path=L"C";classify({m,t2},k,o);OK(o[TV]==1&&k.path[TV]==L"C");} // TV moved to another plug
  {Config k;Target x{L"X",L"Generic",true},y{L"Y",L"Other",false};classify({x,y},k,o);OK(o[TV]==0&&o[MONITOR]==1);}
  OK(pickRefresh({60,120,240},0)==240);OK(pickRefresh({60,120,240},120)==120);OK(pickRefresh({60,119,239},120)==119);OK(pickRefresh({60},30)==60);OK(pickRefresh({},0)==0);
  OK(jsonStr("{\"type\":\"registered\",\"payload\":{\"client-key\" : \"ab\\\"c\"}}","client-key")=="ab\"c");OK(jsonStr("{\"a\":true}","a")=="true");OK(jsonStr("{}","a")=="");
  unsigned char x[6];OK(parseMac("a0:B1:02:03:04:ff",x)&&x[0]==0xa0&&x[5]==255);OK(!parseMac("zz",x));
  OK(tvIsOn("Active")&&!tvIsOn("Active Standby")&&!tvIsOn("Suspend")&&!tvIsOn("Screen Off"));
  printf("%d checks, %d failed\n",n,bad);return bad;}
