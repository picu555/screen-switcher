#include "app.h"
#include <shellapi.h>
#include <shlobj.h>
#include <thread>
#include <atomic>
#include <mutex>
using namespace std;
App app; static atomic<int> job{0}; static mutex sw; static NOTIFYICONDATAW nid{}; static UINT taskbarMsg; static Saved before;
static wstring folder(){ wchar_t p[MAX_PATH]; SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,p); wstring d=wstring(p)+L"\\ScreenSwitcher"; CreateDirectoryW(d.c_str(),nullptr); return d; }
static string readAll(const wstring&p){ string s; HANDLE h=CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr); if(h==INVALID_HANDLE_VALUE)return s; char b[4096];DWORD n; while(ReadFile(h,b,sizeof b,&n,nullptr)&&n)s.append(b,n); CloseHandle(h);return s; }
void save(){ string s=saveConfig(app.cfg); wstring f=folder()+L"\\settings.ini",t=f+L".new"; HANDLE h=CreateFileW(t.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr); if(h==INVALID_HANDLE_VALUE)return; DWORD n;BOOL ok=WriteFile(h,s.data(),(DWORD)s.size(),&n,nullptr);CloseHandle(h); if(ok&&n==s.size())MoveFileExW(t.c_str(),f.c_str(),MOVEFILE_REPLACE_EXISTING); }
void setStartup(bool on){ app.cfg.startup=on; HKEY k; if(!display::demo&&!RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",0,nullptr,0,KEY_SET_VALUE,nullptr,&k,nullptr)){ if(on){ wchar_t p[MAX_PATH];GetModuleFileNameW(nullptr,p,MAX_PATH);wstring v=L"\""+wstring(p)+L"\" --quiet";RegSetValueExW(k,L"ScreenSwitcher",0,REG_SZ,(BYTE*)v.c_str(),(DWORD)(v.size()+1)*2); } else RegDeleteValueW(k,L"ScreenSwitcher"); RegCloseKey(k);} save(); }
void registerHotkeys(bool on){ for(int i=0;i<HK_COUNT;i++){ UnregisterHotKey(app.main,i+1); app.hkBad[i]=on&&app.cfg.hk[i].vk&&!RegisterHotKey(app.main,i+1,app.cfg.hk[i].mods|0x4000,app.cfg.hk[i].vk); } }
static void tray(bool add){ bool light=false;DWORD v=0,n=4; if(!RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"SystemUsesLightTheme",RRF_RT_REG_DWORD,nullptr,&v,&n))light=v; int s=app.st.setup; HICON old=nid.hIcon; nid.cbSize=sizeof nid;nid.hWnd=app.main;nid.uID=1;nid.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP|NIF_SHOWTIP;nid.uCallbackMessage=WM_TRAY; int px=max(16,GetSystemMetrics(SM_CXSMICON)); px=max(px,(int)(16*dpiAt(MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY)))); nid.hIcon=trayIcon(s==MON?0:s==TVO?1:2,px,light);
  wstring t=setupName(s); if(s>=0){ if(wants(s,0))t+=L"\nMonitor: "+describe(0,false); if(wants(s,1))t+=L"\nTV: "+describe(1,false); } wcsncpy(nid.szTip,t.c_str(),127); if(add||!Shell_NotifyIconW(NIM_MODIFY,&nid)){Shell_NotifyIconW(NIM_ADD,&nid);nid.uVersion=NOTIFYICON_VERSION_4;Shell_NotifyIconW(NIM_SETVERSION,&nid);} if(old)DestroyIcon(old); labelRefresh(); }
void refreshState(){ auto p0=app.cfg.path[0],p1=app.cfg.path[1]; app.st=display::query(app.cfg); if(p0!=app.cfg.path[0]||p1!=app.cfg.path[1])save(); }
float scaleFor(HMONITOR m,float design,float monShare,float tvShare){ MONITORINFO i{sizeof i};GetMonitorInfoW(m,&i); auto&t=app.st.s[TV]; bool tv=display::demo?primaryRole(app.st.setup)==TV:t.active&&t.rc.left==i.rcMonitor.left&&t.rc.top==i.rcMonitor.top; return (i.rcMonitor.bottom-i.rcMonitor.top)*(tv?tvShare:monShare)/design; }
struct Msg{int icon;wstring t;int ms;bool spin;};
static void say(int job_,int icon,const wstring&t,int ms,bool spin=false){ if(job_==job)PostMessageW(app.main,WM_BUBBLE,job_,(LPARAM)new Msg{icon,t,ms,spin}); }
struct Done{ Config cfg; bool ok,ask; Thumb th[2]; Saved before; int setup; };
struct Finish{ int id; ~Finish(){PostMessageW(app.main,WM_IDLE,id,0);} }; // tells the window this job is over, however it ended
void startSwitch(int setup){ if(app.goal==setup)return; bool changedMind=app.goal>=0; int id=++job; app.goal=setup; Config cfg=app.cfg; thread([id,setup,cfg,changedMind]()mutable{ Finish fin{id}; lock_guard<mutex> g(sw); auto stop=[id]{return job!=id;}; if(stop())return; State st=display::query(cfg);
    if(st.setup==setup){ say(id,3,changedMind?L"Staying on "+wstring(setupName(setup)):setupName(setup)+wstring(L" is already on"),1800); return; }
    auto*d=new Done{cfg,false,false,{},display::snapshot(),setup}; for(int r=0;r<2;r++)d->th[r]=display::capture(st.s[r],r);
    auto fail=[&](const wchar_t*t){ say(id,4,t,5000); d->cfg=cfg; PostMessageW(app.main,WM_SWITCHED,id,(LPARAM)d); }; bool sure=st.s[TV].active;
    if(wants(setup,TV)&&!st.s[TV].active&&cfg.tvReady()){ say(id,1,L"Turning on the TV",0,true); auto r=tv::prepare(cfg,stop); if(r==tv::CANCELLED||stop()){delete d;return;} if(r==tv::NO_RESPONSE)return fail(L"The TV didn't respond, so nothing changed"); if(r==tv::REFUSED)return fail(L"The TV needs to be set up again in Settings"); sure=true; }
    for(int r=0;r<2;r++) if(wants(setup,r)&&!st.s[r].active){ DWORD t=GetTickCount(),lim=r==TV&&cfg.tvReady()?20000:4000; if(!st.s[r].available)say(id,r,r?L"Waiting for the TV":L"Waiting for the monitor",0,true); while(!st.s[r].available&&GetTickCount()-t<lim&&!stop()){Sleep(400);st=display::query(cfg);} if(stop()){delete d;return;} if(!st.s[r].available)return fail(r?L"Can't see the TV. Check that it's on and plugged in":L"Can't see the monitor. Check that it's on and plugged in"); }
    say(id,setup==MON?0:setup==TVO?1:2,wstring(L"Switching to ")+(setup<2?setupName(setup):setup==BOTH_MON?L"both, monitor as main":L"both, TV as main"),0,true); Sleep(900); if(stop()){delete d;return;}
    d->ok=display::apply(cfg,setup); if(!d->ok){ State now=display::query(cfg); if(now.setup!=st.setup)display::restore(d->before); Sleep(600); return fail(L"That didn't work, so I put things back"); }
    d->cfg=cfg; d->ask=setup==TVO&&!sure; Sleep(700); PostMessageW(app.main,WM_SWITCHED,id,(LPARAM)d); }).detach(); }
void rescue(){ int rid=++job; app.goal=MON; panelClose(); Config c=app.cfg; thread([c,rid]()mutable{ Finish fin{rid}; lock_guard<mutex> g(sw); State s=display::query(c); bool ok=(s.s[0].available&&display::apply(c,MON))||display::extendAll(); int id=job; Sleep(500); say(id,ok?3:4,ok?L"Your monitor is back":L"Couldn't bring the monitor back. Press Windows + P",4000); }).detach(); }
struct TvDone{ int r; string ip,mac,key,input; };
static void tvSay(const wchar_t*t){ PostMessageW(app.main,WM_TVMSG,0,(LPARAM)new wstring(t)); }
void setupTv(){ if(app.tvBusy)return; app.tvBusy=true; app.tvStatus=L"Looking for your TV\u2026"; settingsRedraw(); thread([]{ auto*d=new TvDone{}; auto no=[]{return false;}; auto f=tv::discover(no); if(f.empty())d->r=1; else { d->r=3; for(auto&t:f){ tvSay(f.size()>1?L"Choose Yes on the TV you use with your PC":L"Look at your TV and choose Yes with the remote"); string key; auto r=tv::pair(t.ip,key,d->input,no); if(r==tv::PAIRED){d->r=0;d->ip=t.ip;d->mac=t.mac;d->key=key;break;} d->r=r==tv::DENIED?2:3; } if(!d->r&&d->mac.empty())d->r=4; } PostMessageW(app.main,WM_TVDONE,0,(LPARAM)d); }).detach(); }
void trayMenu(){ HMENU m=CreatePopupMenu(); for(int i=0;i<4;i++)AppendMenuW(m,MF_STRING|(app.st.setup==i?MF_CHECKED:0),10+i,setupName(i)); AppendMenuW(m,MF_SEPARATOR,0,nullptr);AppendMenuW(m,MF_STRING,20,L"Settings");AppendMenuW(m,MF_STRING|(app.cfg.startup?MF_CHECKED:0),21,L"Start with my computer");AppendMenuW(m,MF_SEPARATOR,0,nullptr);AppendMenuW(m,MF_STRING,22,L"Quit"); POINT p;GetCursorPos(&p);SetForegroundWindow(app.main); int k=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,app.main,nullptr);DestroyMenu(m); if(k>=10&&k<14)startSwitch(k-10); if(k==20)settingsOpen(); if(k==21)setStartup(!app.cfg.startup); if(k==22)DestroyWindow(app.main); }
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){ if(m==taskbarMsg&&m){tray(true);return 0;} switch(m){
  case WM_HOTKEY:{ int i=(int)w-1; if(i==HK_OPEN)panelNext(); else if(i==HK_RESCUE)rescue(); else {panelClose();startSwitch(i-1);} return 0; }
  case WM_TRAY:{ static DWORD closed=0; UINT e=LOWORD(l); if(e==WM_LBUTTONDOWN&&panelVisible())closed=GetTickCount(); if(e==NIN_SELECT||e==NIN_KEYSELECT){ if(panelVisible())panelClose(); else if(GetTickCount()-closed>400||!closed)panelOpen(false); } if(e==WM_CONTEXTMENU)trayMenu(); return 0; }
  case WM_BUBBLE:{ unique_ptr<Msg> d((Msg*)l); if((int)w==job)bubbleShow(d->icon,d->t,d->ms,d->spin); return 0; }
  case WM_SWITCHED:{ unique_ptr<Done> d((Done*)l); for(int r=0;r<2;r++){ if(d->th[r].w)app.thumb[r]=move(d->th[r]); } app.cfg.tvIp=d->cfg.tvIp; app.cfg.tvKey=d->cfg.tvKey; refreshState();save();tray(false);settingsRedraw(); if(d->ok&&(int)w==job){ if(d->ask){before=d->before;bubbleAsk(15);} else { int s=d->setup; wstring t=s<2?setupName(s)+wstring(L" is on  \u00B7  ")+describe(s,false):wstring(setupName(s))+L"  \u00B7  "+describe(primaryRole(s),false)+L" + "+describe(1-primaryRole(s),false); bubbleShow(3,t,3200); } } return 0; }
  case WM_ASKKEEP: if(w)bubbleShow(3,L"TV only is on  \u00B7  "+describe(1,false),2500); else { ++job; Saved b=before; thread([b]{lock_guard<mutex> g(sw); display::restore(b); int id=job; Sleep(600); say(id,3,L"Switched back",2500);}).detach(); } return 0;
  case WM_THUMBS:{ unique_ptr<pair<Thumb,Thumb>> t((pair<Thumb,Thumb>*)l); if(t->first.w)app.thumb[0]=move(t->first); if(t->second.w)app.thumb[1]=move(t->second); panelThumbs(); return 0; }
  case WM_TVMSG:{ unique_ptr<wstring> s((wstring*)l); app.tvStatus=*s; settingsRedraw(); return 0; }
  case WM_TVDONE:{ unique_ptr<TvDone> d((TvDone*)l); app.tvBusy=false; app.tvStatus.clear(); const wchar_t*e[]={L"",L"No TV found. Turn it on and try again",L"The TV said no. Try again and choose Yes",L"The TV didn't answer. Try again",L"Connected, but couldn't finish. Try again"}; if(d->r)app.tvStatus=e[d->r]; else { app.cfg.tvIp=d->ip;app.cfg.tvMac=d->mac;app.cfg.tvKey=d->key;app.cfg.tvInput=d->input; app.tvStatus=L"Connected. Which plug on the TV is your PC in?"; settingsRedraw(); int k=askPlug(d->input); if(k)app.cfg.tvInput="HDMI_"+to_string(k); app.tvStatus=app.cfg.tvInput.empty()?L"Pick a plug to finish. Press Set up again":L""; save(); } settingsRedraw(); return 0; }
  case WM_DISPLAYCHANGE: refreshState(); bubbleRecenter(); panelReplace(); SetTimer(h,1,900,nullptr); break;
  case WM_SETTINGCHANGE: SetTimer(h,1,900,nullptr); break;
  case WM_TIMER: KillTimer(h,1); refreshState();save();tray(false);settingsRedraw(); return 0;
  case WM_IDLE: if((int)w==job)app.goal=UNKNOWN; return 0;
  case WM_SHOWAPP: settingsOpen(); return 0;
  case WM_ENDSESSION: if(w)save(); return 0;
  case WM_DESTROY: Shell_NotifyIconW(NIM_DELETE,&nid); save(); PostQuitMessage(0); return 0; }
  return DefWindowProcW(h,m,w,l); }
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,LPWSTR cl,int){ wstring args=cl; bool quiet=args.find(L"--quiet")!=wstring::npos; display::demo=args.find(L"--demo")!=wstring::npos;
  typedef BOOL(WINAPI*F)(HANDLE); if(auto f=(F)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetProcessDpiAwarenessContext"))f((HANDLE)-4);
  if(HWND o=FindWindowW(L"ScreenSwitcherMain",nullptr)){ // a different copy is running: this one takes over
    DWORD pid=0;GetWindowThreadProcessId(o,&pid); wchar_t a[MAX_PATH]{},b[MAX_PATH]{};DWORD n=MAX_PATH; GetModuleFileNameW(nullptr,b,MAX_PATH); if(HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid)){ if(QueryFullProcessImageNameW(p,0,a,&n)&&_wcsicmp(a,b)){PostMessageW(o,WM_CLOSE,0,0);WaitForSingleObject(p,5000);} CloseHandle(p);} }
  CreateMutexW(nullptr,TRUE,L"ScreenSwitcherRunning"); if(GetLastError()==ERROR_ALREADY_EXISTS){ if(HWND o=FindWindowW(L"ScreenSwitcherMain",nullptr)){ DWORD pid;GetWindowThreadProcessId(o,&pid);AllowSetForegroundWindow(pid);PostMessageW(o,WM_SHOWAPP,0,0);} return 0; }
  if(!gfxInit()){MessageBoxW(nullptr,L"Screen Switcher couldn't start its display. Update Windows and try again.",L"Screen Switcher",MB_ICONERROR);return 1;}
  app.cfg=loadConfig(readAll(folder()+L"\\settings.ini")); taskbarMsg=RegisterWindowMessageW(L"TaskbarCreated");
  WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=hi;c.lpszClassName=L"ScreenSwitcherMain";RegisterClassW(&c); app.main=CreateWindowExW(WS_EX_TOOLWINDOW,c.lpszClassName,L"Screen Switcher",WS_POPUP,0,0,0,0,nullptr,nullptr,hi,nullptr);
  bool first=app.cfg.firstRun; panelInit(); labelInit(); refreshState(); registerHotkeys(true); setStartup(app.cfg.startup); tray(true); if(first||!quiet)settingsOpen();
  MSG m; while(GetMessageW(&m,nullptr,0,0)>0){DispatchMessageW(&m);} return 0; }
