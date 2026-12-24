#include "core.h"
#include <sstream>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
using namespace std;
int setupOf(bool m,bool t,bool tp){ if(m&&t)return tp?BOTH_TV:BOTH_MON; if(m)return MON; if(t)return TVO; return UNKNOWN; }
const wchar_t* setupName(int s){ static const wchar_t*n[]={L"Monitor only",L"TV only",L"Both, monitor as main",L"Both, TV as main"}; return s>=0&&s<4?n[s]:L"Screen Switcher"; }
Config::Config(){ hk[HK_OPEN]={3,'S'}; hk[HK_RESCUE]={3,'M'}; } // 1=Alt 2=Ctrl 4=Shift 8=Win
string toU8(const wstring&w){ string o; for(size_t i=0;i<w.size();i++){ unsigned c=w[i]; if(c>=0xD800&&c<0xDC00&&i+1<w.size()) c=0x10000+((c-0xD800)<<10)+((unsigned)w[++i]-0xDC00);
  if(c<0x80)o+=(char)c; else if(c<0x800){o+=(char)(0xC0|c>>6);o+=(char)(0x80|(c&63));} else if(c<0x10000){o+=(char)(0xE0|c>>12);o+=(char)(0x80|((c>>6)&63));o+=(char)(0x80|(c&63));}
  else{o+=(char)(0xF0|c>>18);o+=(char)(0x80|((c>>12)&63));o+=(char)(0x80|((c>>6)&63));o+=(char)(0x80|(c&63));}} return o; }
wstring toW(const string&s){ wstring o; for(size_t i=0;i<s.size();){ unsigned char c=s[i]; int n=c<0x80?0:c<0xE0?1:c<0xF0?2:3; unsigned v=n==0?c:c&(0x3F>>n); i++; while(n--&&i<s.size()) v=v<<6|((unsigned char)s[i++]&63);
  if(v>=0x10000&&sizeof(wchar_t)==2){v-=0x10000;o+=(wchar_t)(0xD800+(v>>10));o+=(wchar_t)(0xDC00+(v&1023));} else o+=(wchar_t)v;} return o; }
string saveConfig(const Config&c){ ostringstream o;
  for(int i=0;i<HK_COUNT;i++) o<<"hotkey"<<i<<"="<<c.hk[i].mods<<","<<c.hk[i].vk<<"\n";
  for(int r=0;r<2;r++){ o<<"screen"<<r<<"="<<toU8(c.path[r])<<"\nhz"<<r<<"="<<c.hz[r]<<"\nlast"<<r<<"="<<c.last[r].w<<","<<c.last[r].h<<","<<c.last[r].hz<<","<<c.last[r].hdr<<"\nname"<<r<<"="<<toU8(c.last[r].name)<<"\n"; }
  o<<"tvIp="<<c.tvIp<<"\ntvMac="<<c.tvMac<<"\ntvKey="<<c.tvKey<<"\ntvInput="<<c.tvInput<<"\nstartup="<<c.startup<<"\nlabel="<<c.label<<"\nlabelOff="<<c.labelOff<<"\n"; return o.str(); }
Config loadConfig(const string&t){ Config c; if(t.empty())return c; map<string,string> m; istringstream in(t); string l;
  while(getline(in,l)){ if(!l.empty()&&l.back()=='\r')l.pop_back(); auto p=l.find('='); if(p!=string::npos)m[l.substr(0,p)]=l.substr(p+1); }
  if(m.empty())return c; c.firstRun=false;
  for(int i=0;i<HK_COUNT;i++){ auto it=m.find("hotkey"+to_string(i)); if(it!=m.end()){int a=0,b=0; if(sscanf(it->second.c_str(),"%d,%d",&a,&b)==2)c.hk[i]={a&15,b&255};} }
  for(int r=0;r<2;r++){ string k=to_string(r); c.path[r]=toW(m["screen"+k]); c.hz[r]=max(0,atoi(m["hz"+k].c_str())); int h=0; sscanf(m["last"+k].c_str(),"%d,%d,%d,%d",&c.last[r].w,&c.last[r].h,&c.last[r].hz,&h); c.last[r].hdr=h; c.last[r].name=toW(m["name"+k]); }
  c.tvIp=m["tvIp"];c.tvMac=m["tvMac"];c.tvKey=m["tvKey"];c.tvInput=m["tvInput"]; c.startup=m.count("startup")?m["startup"]=="1":true; c.label=!m.count("label")||m["label"]=="1"; c.labelOff=atoi(m["labelOff"].c_str()); return c; }
static int tvScore(const Target&t){ wstring n=t.name; for(auto&ch:n)ch=towupper(ch); int s=t.hdmi?1:0; if(n.find(L"LG TV")!=wstring::npos)s+=10; else if(n.find(L"TV")!=wstring::npos)s+=5; return s; }
void classify(const vector<Target>&t,Config&c,int out[2]){
  out[0]=out[1]=-1; vector<int> left;
  for(int i=0;i<(int)t.size();i++){ int r=-1; for(int k=0;k<2;k++) if(!c.path[k].empty()&&c.path[k]==t[i].path)r=k; if(r>=0)out[r]=i; else left.push_back(i); }
  stable_sort(left.begin(),left.end(),[&](int a,int b){return tvScore(t[a])>tvScore(t[b]);});
  auto give=[&](int r,int i){out[r]=i;c.path[r]=t[i].path;};
  if(out[0]<0&&out[1]<0&&left.size()>=2){ give(TV,left.front()); give(MONITOR,left.back()); }
  else for(int i:left){ bool tvish=tvScore(t[i])>=5;
    if(tvish&&out[TV]<0) give(TV,i); else if(!tvish&&out[MONITOR]<0) give(MONITOR,i);
    else if(out[TV]<0&&c.path[TV].empty()&&out[MONITOR]>=0) give(TV,i);
    else if(out[MONITOR]<0&&c.path[MONITOR].empty()&&out[TV]>=0) give(MONITOR,i); }
}
int pickRefresh(const vector<int>&v,int want){ int best=0,mx=0; for(int r:v){ mx=max(mx,r); if(want&&r<=want+1)best=max(best,r);} return want&&best?best:mx; }
string jsonStr(const string&m,const string&key){ string k="\""+key+"\""; size_t p=0; while((p=m.find(k,p))!=string::npos){ size_t q=p+k.size(); while(q<m.size()&&isspace((unsigned char)m[q]))q++; if(q<m.size()&&m[q]==':'){ q++; while(q<m.size()&&isspace((unsigned char)m[q]))q++; string o; if(q<m.size()&&m[q]=='"'){ for(q++;q<m.size()&&m[q]!='"';q++){ if(m[q]=='\\'&&q+1<m.size())q++; o+=m[q]; } } else for(;q<m.size()&&m[q]!=','&&m[q]!='}'&&m[q]!=']';q++) o+=m[q]; return o; } p=q; } return ""; }
string jsonEsc(const string&s){ string o; for(char c:s){ if(c=='"'||c=='\\')o+='\\'; if((unsigned char)c>=32)o+=c; } return o; }
bool parseMac(const string&s,unsigned char o[6]){ unsigned v[6]; if(sscanf(s.c_str(),"%x:%x:%x:%x:%x:%x",v,v+1,v+2,v+3,v+4,v+5)!=6)return false; for(int i=0;i<6;i++){ if(v[i]>255)return false; o[i]=(unsigned char)v[i]; } return true; }
bool tvIsOn(const string&s){ return s.empty()||s=="Active"||s=="Screen Saver"; }
