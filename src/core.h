// Plain logic with no Windows calls, so it can be tested anywhere.
#pragma once
#include <string>
#include <vector>
#include <map>
enum Setup { MON=0, TVO=1, BOTH_MON=2, BOTH_TV=3, UNKNOWN=-1 };
enum Role { MONITOR=0, TV=1 };
inline bool wants(int setup,int role){ return setup>=BOTH_MON || setup==role; }
inline int primaryRole(int setup){ return setup==TVO||setup==BOTH_TV?TV:MONITOR; }
int setupOf(bool monActive,bool tvActive,bool tvPrimary);
const wchar_t* setupName(int setup);
struct Hotkey{ int mods=0,vk=0; bool operator==(const Hotkey&o)const{return mods==o.mods&&vk==o.vk;} };
enum { HK_OPEN=0, HK_MON, HK_TV, HK_BOTHM, HK_BOTHT, HK_RESCUE, HK_COUNT };
struct Last{ int w=0,h=0,hz=0; bool hdr=false; std::wstring name; };
struct Config{
  Hotkey hk[HK_COUNT];
  std::wstring path[2];      // which physical screen plays which role
  int hz[2]={0,0};           // 0 = highest
  Last last[2];
  std::string tvIp,tvMac,tvKey,tvInput;
  bool startup=true,firstRun=true,label=true; int labelOff=0; // label: taskbar text, and how far it was dragged left
  Config();
  bool tvReady()const{return !tvKey.empty()&&!tvIp.empty()&&!tvMac.empty()&&!tvInput.empty();}
};
std::string saveConfig(const Config&);
Config loadConfig(const std::string&);
struct Target{ std::wstring path,name; bool hdmi=false; };
// Decides which connected screen is the monitor and which is the TV. Returns index per role or -1.
void classify(const std::vector<Target>&,Config&,int out[2]);
int pickRefresh(const std::vector<int>& rates,int wanted);
std::string jsonStr(const std::string& msg,const std::string& key);
std::string jsonEsc(const std::string&);
bool parseMac(const std::string&,unsigned char out[6]);
bool tvIsOn(const std::string& powerState);
std::string toU8(const std::wstring&); std::wstring toW(const std::string&);
