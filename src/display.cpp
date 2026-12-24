#include "display.h"
#include <algorithm>
using namespace std;
namespace display{
bool demo=false; static int demoSetup=MON; static int demoHz[2]={240,120};
typedef vector<DISPLAYCONFIG_PATH_INFO> Paths; typedef vector<DISPLAYCONFIG_MODE_INFO> Modes;
static bool qdc(UINT32 flags,Paths&p,Modes&m){ for(int i=0;i<5;i++){ UINT32 a=0,b=0; if(GetDisplayConfigBufferSizes(flags,&a,&b))return false; p.resize(a);m.resize(b);
  LONG r=QueryDisplayConfig(flags,&a,p.data(),&b,m.data(),nullptr); if(r==ERROR_SUCCESS){p.resize(a);m.resize(b);return true;} if(r!=ERROR_INSUFFICIENT_BUFFER)return false; } return false; }
static bool same(const LUID&a,const LUID&b){return a.LowPart==b.LowPart&&a.HighPart==b.HighPart;}
static bool sameT(const DISPLAYCONFIG_PATH_INFO&a,const DISPLAYCONFIG_PATH_INFO&b){return same(a.targetInfo.adapterId,b.targetInfo.adapterId)&&a.targetInfo.id==b.targetInfo.id;}
static bool hdrOn(const DISPLAYCONFIG_PATH_INFO&p){
  struct{DISPLAYCONFIG_DEVICE_INFO_HEADER h;UINT32 value,enc,bpc,mode;} v2{}; v2.h.type=(DISPLAYCONFIG_DEVICE_INFO_TYPE)15;v2.h.size=sizeof v2;v2.h.adapterId=p.targetInfo.adapterId;v2.h.id=p.targetInfo.id;
  if(DisplayConfigGetDeviceInfo(&v2.h)==ERROR_SUCCESS)return v2.mode==2;
  DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO a{};a.header.type=DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO;a.header.size=sizeof a;a.header.adapterId=p.targetInfo.adapterId;a.header.id=p.targetInfo.id;
  return DisplayConfigGetDeviceInfo(&a.header)==ERROR_SUCCESS&&(a.value&2); }
struct Found{ Paths all; vector<Target> t; vector<int> idx; int role[2]; };
static bool find(Config&c,Found&f){ Modes m; if(!qdc(QDC_ALL_PATHS,f.all,m))return false;
  for(int i=0;i<(int)f.all.size();i++){ auto&p=f.all[i]; bool act=p.flags&DISPLAYCONFIG_PATH_ACTIVE; if(!p.targetInfo.targetAvailable&&!act)continue;
    int dup=-1; for(size_t k=0;k<f.idx.size();k++) if(sameT(f.all[f.idx[k]],p))dup=(int)k;
    if(dup>=0){ if(act)f.idx[dup]=i; continue; }
    DISPLAYCONFIG_TARGET_DEVICE_NAME n{}; n.header.type=DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME;n.header.size=sizeof n;n.header.adapterId=p.targetInfo.adapterId;n.header.id=p.targetInfo.id;
    if(DisplayConfigGetDeviceInfo(&n.header)!=ERROR_SUCCESS||!n.monitorDevicePath[0])continue;
    f.t.push_back({n.monitorDevicePath,n.monitorFriendlyDeviceName,n.outputTechnology==DISPLAYCONFIG_OUTPUT_TECHNOLOGY_HDMI}); f.idx.push_back(i); }
  classify(f.t,c,f.role); return true; }
State query(Config&c){ State st;
  if(demo){ const wchar_t*n[]={L"Example monitor",L"Example TV"}; for(int r=0;r<2;r++){auto&s=st.s[r];s.available=true;s.active=wants(demoSetup,r);s.primary=primaryRole(demoSetup)==r;s.name=n[r];s.w=r?3840:3440;s.h=r?2160:1440;s.hz=demoHz[r];s.hdr=r;} st.setup=demoSetup; }
  else{ Found f; Paths ap;Modes am; if(!find(c,f)||!qdc(QDC_ONLY_ACTIVE_PATHS,ap,am))return st;
    for(int r=0;r<2;r++){ if(f.role[r]<0)continue; auto&s=st.s[r]; s.available=true;s.name=f.t[f.role[r]].name; auto&base=f.all[f.idx[f.role[r]]];
      for(auto&p:ap) if(sameT(p,base)){ s.active=true; if(p.sourceInfo.modeInfoIdx<am.size()){auto&sm=am[p.sourceInfo.modeInfoIdx].sourceMode;s.w=sm.width;s.h=sm.height;s.rc={sm.position.x,sm.position.y,(LONG)(sm.position.x+sm.width),(LONG)(sm.position.y+sm.height)};s.primary=!sm.position.x&&!sm.position.y;}
        auto rr=p.targetInfo.refreshRate; if(rr.Denominator)s.hz=(int)((double)rr.Numerator/rr.Denominator+.5); s.hdr=hdrOn(p);
        DISPLAYCONFIG_SOURCE_DEVICE_NAME sn{};sn.header.type=DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;sn.header.size=sizeof sn;sn.header.adapterId=p.sourceInfo.adapterId;sn.header.id=p.sourceInfo.id; if(!DisplayConfigGetDeviceInfo(&sn.header))s.gdi=sn.viewGdiDeviceName; } }
    st.setup=setupOf(st.s[0].active,st.s[1].active,st.s[1].primary); }
  for(int r=0;r<2;r++){ auto&s=st.s[r];auto&l=c.last[r]; if(s.active){l.w=s.w;l.h=s.h;l.hz=s.hz;l.hdr=s.hdr;} if(s.available&&!s.name.empty())l.name=s.name; }
  return st; }
Saved snapshot(){ Saved s;s.demo=demoSetup; if(!demo)qdc(QDC_ONLY_ACTIVE_PATHS,s.p,s.m); return s; }
bool restore(const Saved&s){ if(demo){demoSetup=s.demo;return true;} if(s.p.empty())return false; Saved t=s;
  return SetDisplayConfig((UINT32)t.p.size(),t.p.data(),(UINT32)t.m.size(),t.m.data(),SDC_APPLY|SDC_USE_SUPPLIED_DISPLAY_CONFIG|SDC_SAVE_TO_DATABASE|SDC_ALLOW_CHANGES)==ERROR_SUCCESS; }
bool extendAll(){ if(demo){demoSetup=BOTH_MON;return true;} return SetDisplayConfig(0,nullptr,0,nullptr,SDC_APPLY|SDC_TOPOLOGY_EXTEND)==ERROR_SUCCESS; }
vector<int> rates(const Screen&s){ vector<int> v; if(demo)return s.w==3440?vector<int>{60,120,175,240}:vector<int>{60,120,144,165}; DEVMODEW d{};d.dmSize=sizeof d;
  for(DWORD i=0;EnumDisplaySettingsExW(s.gdi.c_str(),i,&d,0);i++) if((int)d.dmPelsWidth==s.w&&(int)d.dmPelsHeight==s.h&&d.dmDisplayFrequency>1&&!(d.dmDisplayFlags&DM_INTERLACED)) v.push_back(d.dmDisplayFrequency);
  sort(v.begin(),v.end());v.erase(unique(v.begin(),v.end()),v.end());return v; }
bool setRefresh(const Screen&s,int want){ int hz=pickRefresh(rates(s),want); if(!hz)return false; if(demo){demoHz[s.w==3440?0:1]=hz;return true;}
  DEVMODEW d{};d.dmSize=sizeof d; if(!EnumDisplaySettingsExW(s.gdi.c_str(),ENUM_CURRENT_SETTINGS,&d,0))return false; if((int)d.dmDisplayFrequency==hz)return true;
  d.dmDisplayFrequency=hz;d.dmFields=DM_DISPLAYFREQUENCY|DM_PELSWIDTH|DM_PELSHEIGHT; if(ChangeDisplaySettingsExW(s.gdi.c_str(),&d,nullptr,CDS_TEST,nullptr))return false;
  return ChangeDisplaySettingsExW(s.gdi.c_str(),&d,nullptr,CDS_UPDATEREGISTRY,nullptr)==DISP_CHANGE_SUCCESSFUL; }
static bool layoutOk(const State&s,int setup){ return s.s[0].active==wants(setup,0)&&s.s[1].active==wants(setup,1); }
bool apply(Config&c,int setup){
  if(demo){Sleep(300);demoSetup=setup;return true;}
  State st=query(c);
  if(!layoutOk(st,setup)){
    Found f; if(!find(c,f))return false; Paths use; int order[2]={primaryRole(setup),1-primaryRole(setup)};
    for(int r:order){ if(!wants(setup,r))continue; if(f.role[r]<0)return false; auto want=f.all[f.idx[f.role[r]]]; const DISPLAYCONFIG_PATH_INFO*pick=nullptr;
      auto freeSrc=[&](const DISPLAYCONFIG_PATH_INFO&p){ for(auto&u:use) if(same(u.sourceInfo.adapterId,p.sourceInfo.adapterId)&&u.sourceInfo.id==p.sourceInfo.id)return false; return true; };
      for(auto&p:f.all) if(sameT(p,want)&&freeSrc(p)&&(!pick||((p.flags&DISPLAYCONFIG_PATH_ACTIVE)&&!(pick->flags&DISPLAYCONFIG_PATH_ACTIVE))))pick=&p;
      if(!pick)return false; auto p=*pick; p.flags=DISPLAYCONFIG_PATH_ACTIVE;p.sourceInfo.modeInfoIdx=p.targetInfo.modeInfoIdx=DISPLAYCONFIG_PATH_MODE_IDX_INVALID;p.sourceInfo.statusFlags=0;p.targetInfo.statusFlags=0;use.push_back(p); }
    // First ask Windows for the layout it remembers for these screens, then let it work one out.
    LONG r=SetDisplayConfig((UINT32)use.size(),use.data(),0,nullptr,SDC_APPLY|SDC_TOPOLOGY_SUPPLIED|SDC_ALLOW_PATH_ORDER_CHANGES);
    if(r!=ERROR_SUCCESS){ for(auto&p:use){p.targetInfo.refreshRate={0,0};p.targetInfo.scanLineOrdering=DISPLAYCONFIG_SCANLINE_ORDERING_UNSPECIFIED;p.targetInfo.scaling=DISPLAYCONFIG_SCALING_PREFERRED;}
      r=SetDisplayConfig((UINT32)use.size(),use.data(),0,nullptr,SDC_APPLY|SDC_USE_SUPPLIED_DISPLAY_CONFIG|SDC_SAVE_TO_DATABASE|SDC_ALLOW_CHANGES); }
    if(r!=ERROR_SUCCESS)return false;
    for(int i=0;i<25;i++){ st=query(c); if(layoutOk(st,setup))break; Sleep(200); }
    if(!layoutOk(st,setup))return false;
    Sleep(700); st=query(c); // a screen that just woke up needs a moment before its refresh rate is touched
  }
  if(setup>=BOTH_MON&&!st.s[primaryRole(setup)].primary){ // slide the desktop so the chosen screen sits at 0,0
    Paths p;Modes m; if(!qdc(QDC_ONLY_ACTIVE_PATHS,p,m))return false; auto&t=st.s[primaryRole(setup)].rc; for(auto&x:m) if(x.infoType==DISPLAYCONFIG_MODE_INFO_TYPE_SOURCE){x.sourceMode.position.x-=t.left;x.sourceMode.position.y-=t.top;}
    if(SetDisplayConfig((UINT32)p.size(),p.data(),(UINT32)m.size(),m.data(),SDC_APPLY|SDC_USE_SUPPLIED_DISPLAY_CONFIG|SDC_SAVE_TO_DATABASE|SDC_ALLOW_CHANGES)!=ERROR_SUCCESS)return false;
    Sleep(300); st=query(c); }
  for(int r=0;r<2;r++) if(st.s[r].active)setRefresh(st.s[r],c.hz[r]);
  Sleep(200); return query(c).setup==setup; }
Thumb capture(const Screen&s,int role){ Thumb t; if(!s.active||s.w<=0||s.h<=0)return t; t.w=demo?512:1024;t.h=t.w*s.h/s.w; t.px.resize(t.w*t.h);
  if(demo){ for(int y=0;y<t.h;y++)for(int x=0;x<t.w;x++){ DWORD c; if(!role){ c=0x24507a; if(x>40&&x<270&&y>25&&y<165)c=y<45?0xc9ced6:(y%22<6&&x>60&&x<240&&y>58)?0xb5bcc6:0xf4f5f7; if(x>290&&x<475&&y>40&&y<150)c=(y%20<5&&x>305&&x<305+60+(y*7)%80&&y>55)?0x5DCAA5:0x1e1f26; if(y>t.h-16)c=0x10161f; }
      else{ c=0xf0997b; int dx=x-350,dy=y-115; if(dx*dx+dy*dy<45*45)c=0xfac775; int a=210-abs((x%260)-130)*2/3; if(y>a)c=0x534ab7; if(y>250-abs(((x+90)%340)-170)/3)c=0x26215c; } t.px[y*t.w+x]=c|0xFF000000; } return t; }
  HDC sdc=GetDC(nullptr),d=CreateCompatibleDC(sdc); BITMAPINFO bi{};bi.bmiHeader={sizeof(BITMAPINFOHEADER),t.w,-t.h,1,32,BI_RGB}; void*bits=nullptr; HBITMAP b=CreateDIBSection(d,&bi,DIB_RGB_COLORS,&bits,nullptr,0);
  if(b){auto o=SelectObject(d,b);SetStretchBltMode(d,HALFTONE);SetBrushOrgEx(d,0,0,nullptr); if(StretchBlt(d,0,0,t.w,t.h,sdc,s.rc.left,s.rc.top,s.w,s.h,SRCCOPY)){GdiFlush();memcpy(t.px.data(),bits,t.px.size()*4);for(auto&p:t.px)p|=0xFF000000;}else t={}; SelectObject(d,o);DeleteObject(b);} else t={};
  DeleteDC(d);ReleaseDC(nullptr,sdc);return t; }
}
