#include "tv.h"
#include <memory>
#include <winhttp.h>
#include <iphlpapi.h>
#include <ws2tcpip.h>
#include "pairing.h"
using namespace std;
namespace tv{
struct WsaInit{WsaInit(){WSADATA d;WSAStartup(MAKEWORD(2,2),&d);}} wsaInit;
struct Net{ in_addr ip; int prefix; bool gateway; };
static vector<Net> nets(){ vector<Net> o; ULONG n=32768; vector<char> b; ULONG r; do{b.resize(n);r=GetAdaptersAddresses(AF_INET,GAA_FLAG_INCLUDE_GATEWAYS|GAA_FLAG_SKIP_DNS_SERVER,nullptr,(IP_ADAPTER_ADDRESSES*)b.data(),&n);}while(r==ERROR_BUFFER_OVERFLOW); if(r)return o;
  for(auto*a=(IP_ADAPTER_ADDRESSES*)b.data();a;a=a->Next){ if(a->OperStatus!=IfOperStatusUp||a->IfType==IF_TYPE_SOFTWARE_LOOPBACK)continue; for(auto*u=a->FirstUnicastAddress;u;u=u->Next) o.push_back({((sockaddr_in*)u->Address.lpSockaddr)->sin_addr,u->OnLinkPrefixLength,a->FirstGatewayAddress!=nullptr}); } return o; }
static bool isPrivate(in_addr a){ unsigned h=ntohl(a.s_addr); return h>>24==10||h>>20==0xAC1||h>>16==0xC0A8; }
static string str(in_addr a){ char b[32]{}; inet_ntop(AF_INET,&a,b,sizeof b); return b; }
static string macOf(const string&ip){ in_addr a; if(inet_pton(AF_INET,ip.c_str(),&a)!=1)return ""; if((ntohl(a.s_addr)>>24)==127)return "02:00:00:00:00:01"; ULONG m[2]{},n=6; if(SendARP(a.s_addr,0,m,&n)||n!=6)return ""; auto*p=(BYTE*)m; char b[32]; snprintf(b,sizeof b,"%02x:%02x:%02x:%02x:%02x:%02x",p[0],p[1],p[2],p[3],p[4],p[5]); return b; }
static vector<string> openHosts(const vector<string>&ips,int ms,Stop stop){ vector<string> ok; struct S{SOCKET s;string ip;}; 
  for(size_t at=0;at<ips.size()&&!stop();at+=60){ vector<S> v; for(size_t i=at;i<min(ips.size(),at+60);i++){ SOCKET s=socket(AF_INET,SOCK_STREAM,0); if(s==INVALID_SOCKET)continue; u_long nb=1;ioctlsocket(s,FIONBIO,&nb); sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(3001);inet_pton(AF_INET,ips[i].c_str(),&a.sin_addr);connect(s,(sockaddr*)&a,sizeof a);v.push_back({s,ips[i]}); }
    DWORD end=GetTickCount()+ms; vector<bool> done(v.size()); while((int)(end-GetTickCount())>0){ fd_set w,e;FD_ZERO(&w);FD_ZERO(&e);int n=0;for(size_t i=0;i<v.size();i++)if(!done[i]){FD_SET(v[i].s,&w);FD_SET(v[i].s,&e);n++;} if(!n)break; int left=(int)(end-GetTickCount()); if(left<=0)break; timeval t{0,min(left,100)*1000}; if(select(0,nullptr,&w,&e,&t)<=0)continue; for(size_t i=0;i<v.size();i++)if(!done[i]){ if(FD_ISSET(v[i].s,&w)){done[i]=true;ok.push_back(v[i].ip);} else if(FD_ISSET(v[i].s,&e))done[i]=true; } }
    for(auto&x:v)closesocket(x.s); } return ok; }
struct Ws{ HINTERNET ses=nullptr,con=nullptr,req=nullptr,ws=nullptr; int id=0;
  ~Ws(){ if(ws)WinHttpCloseHandle(ws); if(req)WinHttpCloseHandle(req); if(con)WinHttpCloseHandle(con); if(ses)WinHttpCloseHandle(ses); }
  bool open(const string&ip,int port,bool tls,int ms){ ses=WinHttpOpen(L"ScreenSwitcher",WINHTTP_ACCESS_TYPE_NO_PROXY,nullptr,nullptr,0); if(!ses)return false; WinHttpSetTimeouts(ses,ms,ms,ms,ms);
    con=WinHttpConnect(ses,toW(ip).c_str(),(INTERNET_PORT)port,0); if(!con)return false; req=WinHttpOpenRequest(con,L"GET",L"/",nullptr,nullptr,nullptr,tls?WINHTTP_FLAG_SECURE:0); if(!req)return false;
    if(tls){ DWORD f=SECURITY_FLAG_IGNORE_UNKNOWN_CA|SECURITY_FLAG_IGNORE_CERT_CN_INVALID|SECURITY_FLAG_IGNORE_CERT_DATE_INVALID|SECURITY_FLAG_IGNORE_CERT_WRONG_USAGE; WinHttpSetOption(req,WINHTTP_OPTION_SECURITY_FLAGS,&f,sizeof f); }
    if(!WinHttpSetOption(req,WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET,nullptr,0)||!WinHttpSendRequest(req,nullptr,0,nullptr,0,0,0)||!WinHttpReceiveResponse(req,nullptr))return false;
    ws=WinHttpWebSocketCompleteUpgrade(req,0); return ws!=nullptr; }
  bool send(const string&s){ return WinHttpWebSocketSend(ws,WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,(void*)s.data(),(DWORD)s.size())==NO_ERROR; }
  bool recv(string&o,int ms){ o.clear(); DWORD t=ms; WinHttpSetOption(ws,WINHTTP_OPTION_RECEIVE_TIMEOUT,&t,sizeof t); char b[8192]; for(;;){ DWORD n=0;WINHTTP_WEB_SOCKET_BUFFER_TYPE ty; if(WinHttpWebSocketReceive(ws,b,sizeof b,&n,&ty)!=NO_ERROR||ty==WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE)return false; o.append(b,n); if(ty==WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE)return true; if(o.size()>1<<20)return false; } }
  string ask(const string&uri,const string&payload="{}"){ string i="r"+to_string(++id),m; if(!send("{\"type\":\"request\",\"id\":\""+i+"\",\"uri\":\"ssap://"+uri+"\",\"payload\":"+payload+"}"))return ""; for(int k=0;k<10;k++){ if(!recv(m,4000))return ""; if(m.find("\"id\":\""+i+"\"")!=string::npos)return m; } return ""; } };
static bool openTv(unique_ptr<Ws>&w,const string&ip,int ms){ w.reset(new Ws); if(w->open(ip,3001,true,ms))return true; w.reset(new Ws); return w->open(ip,3000,false,ms); }
// 1 = accepted, 0 = refused, -1 = no answer
static int login(Ws&w,string&key,int waitMs){ string msg=string("{\"type\":\"register\",\"id\":\"reg0\",\"payload\":")+PAIRING_OPEN; if(!key.empty())msg+=",\"client-key\":\""+jsonEsc(key)+"\""; msg+="}}"; if(!w.send(msg))return -1; string m;
  for(int i=0;i<6;i++){ if(!w.recv(m,waitMs))return -1; string t=jsonStr(m,"type"); if(t=="registered"){string k=jsonStr(m,"client-key"); if(!k.empty())key=k; return 1;} if(t=="error")return 0; } return -1; }
vector<Found> discover(Stop stop){ vector<string> ips; char ov[64]{}; if(GetEnvironmentVariableA("SCREENSWITCHER_TEST_TV",ov,sizeof ov))ips.push_back(ov);
  else for(auto&n:nets()){ if(!n.gateway||!isPrivate(n.ip))continue; unsigned h=ntohl(n.ip.s_addr); for(unsigned i=1;i<255;i++){ unsigned a=(h&0xFFFFFF00)|i; if(a==h)continue; in_addr x;x.s_addr=htonl(a);ips.push_back(str(x)); } }
  vector<Found> o; for(auto&ip:openHosts(ips,1500,stop)){ if(stop())break; unique_ptr<Ws> w; if(!openTv(w,ip,3000))continue; string m; if(w->send("{\"type\":\"hello\",\"id\":\"h\",\"payload\":{}}")&&w->recv(m,3000)&&m.find("hello")!=string::npos)o.push_back({ip,macOf(ip)}); } return o; }
PairResult pair(const string&ip,string&key,string&input,Stop stop){ unique_ptr<Ws> w; if(!openTv(w,ip,5000))return NOANSWER; int r=login(*w,key,60000); if(r<0||stop())return NOANSWER; if(!r)return DENIED;
  string app=jsonStr(w->ask("com.webos.applicationManager/getForegroundAppInfo"),"appId"); auto p=app.find(".hdmi"); input=p!=string::npos&&p+5<app.size()?string("HDMI_")+app[p+5]:""; return PAIRED; }
static void wol(const string&mac,const string&ip){ BYTE m[6]; if(!parseMac(mac,m))return; BYTE pk[102]; memset(pk,255,6); for(int i=0;i<16;i++)memcpy(pk+6+i*6,m,6);
  auto shoot=[&](in_addr from,unsigned to){ SOCKET s=socket(AF_INET,SOCK_DGRAM,0); if(s==INVALID_SOCKET)return; BOOL y=1;setsockopt(s,SOL_SOCKET,SO_BROADCAST,(char*)&y,sizeof y); sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr=from;bind(s,(sockaddr*)&a,sizeof a); a.sin_addr.s_addr=htonl(to);a.sin_port=htons(9);sendto(s,(char*)pk,sizeof pk,0,(sockaddr*)&a,sizeof a);closesocket(s); };
  for(auto&n:nets()){ if(!isPrivate(n.ip))continue; unsigned h=ntohl(n.ip.s_addr),mask=n.prefix?~0u<<(32-n.prefix):0; shoot(n.ip,0xFFFFFFFF); shoot(n.ip,h|~mask); }
  in_addr t,any{}; if(inet_pton(AF_INET,ip.c_str(),&t)==1)shoot(any,ntohl(t.s_addr)); }
WakeResult prepare(Config&c,Stop stop){ DWORD start=GetTickCount(); bool looked=false;
  while(GetTickCount()-start<30000){ if(stop())return CANCELLED; wol(c.tvMac,c.tvIp);
    if(!openHosts({c.tvIp},1000,stop).empty()){ unique_ptr<Ws> w; if(openTv(w,c.tvIp,3000)){ string key=c.tvKey; int r=login(*w,key,4000); if(!r)return REFUSED; if(r>0){ c.tvKey=key;
        string st=jsonStr(w->ask("com.webos.service.tvpower/power/getPowerState"),"state");
        if(st=="Screen Off")w->ask("com.webos.service.tvpower/power/turnOnScreen","{\"standbyMode\":\"active\"}");
        else if(tvIsOn(st)){ string a=w->ask("tv/switchInput","{\"inputId\":\""+jsonEsc(c.tvInput)+"\"}"); if(jsonStr(a,"returnValue")=="true")return READY; } } } }
    else if(!looked&&GetTickCount()-start>12000){ looked=true; for(auto&f:discover(stop)) if(f.mac==c.tvMac)c.tvIp=f.ip; } // the TV may have a new address
    for(int i=0;i<10&&!stop();i++)Sleep(100); }
  return NO_RESPONSE; }
}
