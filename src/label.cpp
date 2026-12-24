// The small "Monitor · 240 Hz" label that sits on the taskbar, left of the icons.
#include "app.h"
#include <windowsx.h>
#include <cstdlib>
#include <cmath>
using namespace std;
static Canvas cv; static wstring txt; static RECT bar,at; static float W=0; static bool hov=false,down=false,moved=false,on=false; static int downX,downOff; static DWORD closed;
static bool lightBar(){ DWORD v=0,n=4; return !RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"SystemUsesLightTheme",RRF_RT_REG_DWORD,nullptr,&v,&n)&&v; }
// Finds the taskbar and where its icons start. False when there is no taskbar to sit on right now.
static bool findBar(HWND&tb,RECT&b,int&icons,RECT&mon){ MONITORINFO mi{sizeof mi};GetMonitorInfoW(MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY),&mi);mon=mi.rcMonitor; float s=dpiAt(MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY));
  if(display::demo){tb=nullptr;b=mon;b.top=b.bottom-(int)(48*s);icons=b.right-(int)(230*s);return true;}
  tb=FindWindowW(L"Shell_TrayWnd",nullptr); if(!tb||!IsWindowVisible(tb)||!GetWindowRect(tb,&b))return false; if(b.bottom-b.top>b.right-b.left||b.top>=mon.bottom-6||b.bottom<=mon.top+6)return false; // sideways or tucked away
  RECT n{}; HWND t=FindWindowExW(tb,nullptr,L"TrayNotifyWnd",nullptr); icons=t&&GetWindowRect(t,&n)&&n.left>(b.left+b.right)/2&&n.left<b.right?n.left:b.right-(int)(300*s); return true; }
static bool fullScreen(const RECT&m){ HWND f=GetForegroundWindow(); if(!f)return false; wchar_t c[64]{};GetClassNameW(f,c,64); for(auto k:{L"Progman",L"WorkerW",L"Shell_TrayWnd",L"ScreenSwitcherPanel",L"ScreenSwitcherSettings",L"ScreenSwitcherBubble",L"ScreenSwitcherMain",L"Windows.UI.Core.CoreWindow",L"XamlExplorerHostIslandWindow"})if(!wcscmp(c,k))return false; RECT r; return GetWindowRect(f,&r)&&r.left<=m.left&&r.top<=m.top&&r.right>=m.right&&r.bottom>=m.bottom; }
static bool under(HWND tb){ for(HWND h=GetWindow(cv.hwnd,GW_HWNDPREV);h;h=GetWindow(h,GW_HWNDPREV))if(h==tb)return true; return false; }
static void draw(){ if(!cv.begin())return; bool l=lightBar(); auto c=l?col(0x1a1a1a):col(0xffffff); float H=cv.ph/cv.scale; int s=app.st.setup; RF p=rf(2,4,W-4,H-8); cv.fill(p,5,hov?col(l?0:0xffffff,l?.06f:.1f):col(0,.012f)); // nearly invisible, but it keeps the whole label clickable
  cv.icon(s==MON?0:s==TVO?1:2,20,H/2,16,c); cv.text(txt,rf(34,0,W-40,H),12,c,-1); cv.end(at.left,at.top,1); }
static void update(bool redraw){ HWND tb;RECT m; int icons; if(!app.cfg.label||app.st.setup<0||!findBar(tb,bar,icons,m)||fullScreen(m)){ if(on){on=false;ShowWindow(cv.hwnd,SW_HIDE);} return; }
  int s=app.st.setup; wstring t=s==MON?L"Monitor":s==TVO?L"TV":s==BOTH_MON?L"Both  \u00B7  Monitor main":L"Both  \u00B7  TV main"; if(s<2){auto d=describe(s,false);if(!d.empty())t+=L"  \u00B7  "+d;}
  float sc=dpiAt(MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY)); int h=bar.bottom-bar.top; if(!cv.rt)cv.size(60,h/sc,sc); if(t!=txt||sc!=cv.scale||W==0){txt=t;W=cv.width(t,12)+46;redraw=true;} if(cv.pw!=(int)ceil(W*sc)||cv.ph!=h){cv.size(W,h/sc,sc);redraw=true;}
  int x=icons-cv.pw-(int)((4+app.cfg.labelOff)*sc); x=max((int)bar.left,min(x,(int)bar.right-cv.pw)); if(x!=at.left||bar.top!=at.top){at={x,bar.top,x+cv.pw,bar.bottom};redraw=true;}
  if(redraw||!on)draw(); if(!on){on=true;ShowWindow(cv.hwnd,SW_SHOWNOACTIVATE);} if(tb&&under(tb))SetWindowPos(cv.hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); }
static void follow(){ if(!down)return; POINT p;GetCursorPos(&p);int d=downX-p.x; if(abs(d)>6*cv.scale)moved=true; if(moved&&app.cfg.labelOff!=downOff+(int)(d/cv.scale)){app.cfg.labelOff=downOff+(int)(d/cv.scale);update(true);} }
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){ switch(m){ case WM_TIMER:if(w==2)follow();else update(false);return 0;
  case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
  case WM_SETCURSOR:SetCursor(LoadCursor(nullptr,moved?IDC_SIZEWE:IDC_ARROW));return TRUE;
  case WM_MOUSEMOVE:{ if(down)follow(); else if(!hov){hov=true;draw();TRACKMOUSEEVENT t{sizeof t,TME_LEAVE,h,0};TrackMouseEvent(&t);} return 0; }
  case WM_MOUSELEAVE:hov=false;draw();return 0;
  case WM_LBUTTONDOWN:{POINT p;GetCursorPos(&p);closed=panelVisible()?GetTickCount():0;down=true;moved=false;downX=p.x;downOff=app.cfg.labelOff;SetCapture(h);SetTimer(h,2,15,nullptr);return 0;}
  case WM_LBUTTONUP: if(!down)return 0; follow(); down=false;KillTimer(h,2);ReleaseCapture(); if(moved){moved=false;save();} else if(panelVisible())panelClose(); else if(!closed||GetTickCount()-closed>500)panelOpen(false); return 0;
  case WM_CAPTURECHANGED:if(down&&(HWND)l!=h){if(moved)save();down=moved=false;KillTimer(h,2);}return 0;
  case WM_RBUTTONUP:trayMenu();return 0; } return DefWindowProcW(h,m,w,l); }
static void CALLBACK moved_(HWINEVENTHOOK,DWORD,HWND,LONG,LONG,DWORD,DWORD){ update(false); }
void labelInit(){ WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"ScreenSwitcherLabel";RegisterClassW(&c); cv.hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,c.lpszClassName,L"Screen Switcher label",WS_POPUP,0,0,1,1,nullptr,nullptr,c.hInstance,nullptr); SetTimer(cv.hwnd,1,250,nullptr); SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,moved_,0,0,WINEVENT_OUTOFCONTEXT); }
void labelRefresh(){ if(cv.hwnd)update(true); }
