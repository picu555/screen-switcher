#include "app.h"
#include <cmath>
#include <atomic>
#include <thread>
#include <windowsx.h>
using namespace std;
static const float W=940,H=272,M=30; // design size and the soft shadow margin around it
static Canvas cv; static bool vis=false,cycling=false,live=false; static int sel=0,hover=-1; static float open_=0,glow[4]; static int px,py; static ID2D1Bitmap*back,*pic[2]; static bool dirty[2]; static Thumb backT; static atomic<bool> grabbing{false};
static RF tile(int i){ const float x[4]={22,216,434,680}; return rf(M+x[i],M+26,i<2?178:232,164); }
static RF group(){ return rf(M+420,M+12,W-420-14,H-12-40); }
static void unload(){ if(back)back->Release();back=nullptr; for(auto&p:pic){if(p)p->Release();p=nullptr;} dirty[0]=dirty[1]=true; }
wstring describe(int r,bool size){ auto&s=app.st.s[r]; auto&l=app.cfg.last[r]; int w=s.active?s.w:l.w,h=s.active?s.h:l.h,hz=s.active?s.hz:l.hz; bool hdr=s.active?s.hdr:l.hdr; if(!hz)return s.active?L"On now":size?L"Not used yet":L""; wstring o=to_wstring(hz)+L" Hz"; if(size)o+=L"  \u00B7  "+to_wstring(w)+L" \u00D7 "+to_wstring(h)+L"  \u00B7  "+(hdr?L"HDR on":L"HDR off"); return o; }
static void draw(){ if(!vis)return; if(!cv.rt){unload();if(!cv.size(W+2*M,H+2*M,cv.scale))return;} if(!back)back=cv.bitmap(backT); for(int r=0;r<2;r++)if(dirty[r]){if(pic[r])pic[r]->Release();pic[r]=cv.bitmap(app.thumb[r]);dirty[r]=false;}
  if(!cv.begin())return; float e=1-pow(1-open_,3.f),cx=M+W/2,cy=M+H/2,s=mix(.94f,1,e); cv.xf(s,cx,cy);
  for(int i=0;i<14;i++)cv.fill(rf(M-14+i,M-8+i,W+28-2*i,H+30-2*i),40-i*.8f,col(0,.018f));
  RF p=rf(M,M,W,H); cv.image(back,p,30); cv.fill(p,30,col(0x1c1c26,.44f)); cv.stroke(rf(M+.5f,M+.5f,W-1,H-1),29.5f,col(0xffffff,.2f));
  float g=max(glow[2],glow[3]); cv.fill(group(),22,col(0xffffff,.05f+.11f*g));
  for(int i=0;i<4;i++){ RF t=tile(i); int r=i==1||i==3?TV:MONITOR; float k=glow[i],tx=(t.left+t.right)/2,ty=(t.top+t.bottom)/2; cv.xf(s*(1+.045f*k),cx+(tx-cx),cy+(ty-cy),(tx-cx)*(s-1),(ty-cy)*(s-1));
    if(k>.02f)for(int j=0;j<9;j++)cv.fill(rf(t.left-6+j,t.top-1+j,t.right-t.left+12-2*j,t.bottom-t.top+16-2*j),24-j*.5f,col(0,.03f*k));
    cv.fill(t,18,col(0xffffff,mix(hover==i?.2f:.1f,.94f,k)));
    float iw=t.right-t.left-24,ar=app.thumb[r].w?(float)app.thumb[r].w/app.thumb[r].h:(app.cfg.last[r].h?(float)app.cfg.last[r].w/app.cfg.last[r].h:r?1.78f:2.39f),ih=iw/ar; if(ih>104){ih=104;iw=ih*ar;} RF im=rf(tx-iw/2,t.top+12+(104-ih)/2,iw,ih);
    bool on=app.st.s[r].active; if(pic[r]){ cv.image(pic[r],im,7); if(!on)cv.fill(im,7,col(0x15151c,.45f)); } else { cv.fill(im,7,col(0x2a2c36,.9f)); cv.icon(r,tx,(im.top+im.bottom)/2,30,col(0xffffff,.7f)); }
    wstring l=i<2?describe(r,false):r?L"TV as main":L"Monitor as main"; if(l.empty())l=L"Not used yet"; auto c=k>.5f?col(0x1a1a1f):col(0xffffff,.95f); cv.text(l,rf(t.left,t.bottom-40,t.right-t.left,30),14,c,0); }
  cv.xf(s,cx,cy); const wchar_t*n[]={L"Monitor only",L"TV only"}; for(int i=0;i<2;i++){RF t=tile(i);cv.text(n[i],rf(t.left,M+198,t.right-t.left,26),15,col(0xffffff),0,true);} RF gr=group(); cv.text(L"Both",rf(gr.left,M+198,gr.right-gr.left,26),15,col(0xffffff),0,true);
  wstring d=sel<2?setupName(sel)+wstring(L"  \u00B7  ")+describe(sel,true):L"Monitor  "+describe(0,false)+L"   +   TV  "+describe(1,false); if(sel>=2&&(!app.cfg.last[0].hz||!app.cfg.last[1].hz))d=setupName(sel); cv.text(d,rf(M,M+H-34,W,22),13,col(0xffffff,.78f),0);
  cv.end(px,py,e); }
bool panelVisible(){return vis;}
void panelClose(){ if(!vis)return; vis=false; for(int i=1;i<=4;i++)KillTimer(cv.hwnd,i); ShowWindow(cv.hwnd,SW_HIDE); unload(); }
static void animate(){ SetTimer(cv.hwnd,1,10,nullptr); }
static void choose(int i){ panelClose(); startSwitch(i); }
static void grab(){ if(grabbing.exchange(true))return; State st=app.st; HWND to=app.main; thread([st,to]{ auto*t=new pair<Thumb,Thumb>(display::capture(st.s[0],0),display::capture(st.s[1],1)); if(!PostMessageW(to,WM_THUMBS,0,(LPARAM)t))delete t; grabbing=false; }).detach(); }
void panelThumbs(){ dirty[0]=dirty[1]=true; if(vis)draw(); }
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){ switch(m){
  case WM_TIMER: if(w==1){ bool more=false; static LARGE_INTEGER f,last; LARGE_INTEGER now; if(!f.QuadPart)QueryPerformanceFrequency(&f); QueryPerformanceCounter(&now); float dt=min(.1f,(float)(now.QuadPart-last.QuadPart)/f.QuadPart); last=now; if(open_<1){open_=min(1.f,open_+dt/.22f);more=true;} for(int i=0;i<4;i++){float g=i==sel?1:0; if(fabs(glow[i]-g)>.004f){glow[i]+=(g-glow[i])*min(1.f,dt*16);more=true;}else glow[i]=g;} draw(); if(!more)KillTimer(h,1); }
    else if(w==2){ bool held=false; for(int k:{VK_CONTROL,VK_MENU,VK_SHIFT,VK_LWIN,VK_RWIN})held|=(GetAsyncKeyState(k)&0x8000)!=0; if(!held){ KillTimer(h,2); if(sel!=app.current())choose(sel); } else SetTimer(h,2,150,nullptr); }
    else if(w==3)grab(); else if(w==4&&GetForegroundWindow()!=h)panelClose(); return 0;
  case WM_MOUSEMOVE:{ float x=GET_X_LPARAM(l)/cv.scale,y=GET_Y_LPARAM(l)/cv.scale; int n=-1; for(int i=0;i<4;i++)if(in(tile(i),x,y))n=i; if(n!=hover){hover=n;animate();} TRACKMOUSEEVENT t{sizeof t,TME_LEAVE,h,0};TrackMouseEvent(&t); return 0; }
  case WM_MOUSELEAVE: hover=-1;animate();return 0;
  case WM_SETCURSOR: SetCursor(LoadCursor(nullptr,hover>=0?IDC_HAND:IDC_ARROW));return TRUE;
  case WM_LBUTTONUP:{ float x=GET_X_LPARAM(l)/cv.scale,y=GET_Y_LPARAM(l)/cv.scale; for(int i=0;i<4;i++)if(in(tile(i),x,y)){choose(i);break;} return 0; }
  case WM_KEYDOWN: if(w==VK_ESCAPE)panelClose(); else if(w==VK_RETURN||w==VK_SPACE)choose(sel); else if(w==VK_RIGHT||w==VK_LEFT||w==VK_TAB){ bool b=w==VK_LEFT||(w==VK_TAB&&GetKeyState(VK_SHIFT)<0); sel=(sel+(b?3:1))%4;KillTimer(h,2);animate(); } return 0;
  case WM_ACTIVATE: if(LOWORD(w)==WA_INACTIVE&&vis)panelClose(); return 0; }
  return DefWindowProcW(h,m,w,l); }
void panelInit(){ WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"ScreenSwitcherPanel"; RegisterClassW(&c); cv.hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW,c.lpszClassName,L"Screen Switcher",WS_POPUP,0,0,1,1,nullptr,nullptr,c.hInstance,nullptr);
  typedef BOOL(WINAPI*F)(HWND,DWORD); auto f=(F)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetWindowDisplayAffinity"); live=f&&f(cv.hwnd,0x11); } // keeps the switcher out of its own previews
static bool place(bool hot){ POINT pt{0,0}; if(!hot)GetCursorPos(&pt); HMONITOR mon=MonitorFromPoint(pt,MONITOR_DEFAULTTOPRIMARY); MONITORINFO mi{sizeof mi};GetMonitorInfoW(mon,&mi); RECT wa=mi.rcWork; float s=scaleFor(mon,H,.31f,.38f)*(hot?1:.8f); s=min(s,(wa.right-wa.left)*.92f/(W+2*M)); unload(); if(!cv.size(W+2*M,H+2*M,s))return false;
  px=hot?(wa.left+wa.right-cv.pw)/2:wa.right-cv.pw+(int)(14*s); py=hot?(wa.top+wa.bottom-cv.ph)/2:wa.bottom-cv.ph+(int)(14*s); px=max(px,(int)(wa.left-M*s)); return true; }
static void frost(){ float s=cv.scale; backT=frosted({px+(int)(M*s),py+(int)(M*s),px+(int)((M+W)*s),py+(int)((M+H)*s)}); }
void panelReplace(){ if(!vis)return; if(!place(cycling)){panelClose();return;} if(live)frost(); draw(); SetWindowPos(cv.hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); } // the main screen changed while open
void panelOpen(bool hot){ if(vis)return; refreshState(); for(int r=0;r<2;r++)if(app.st.s[r].active)app.thumb[r]=display::capture(app.st.s[r],r); if(!place(hot))return; frost();
  sel=app.current()<0?0:app.current(); hover=-1; for(int i=0;i<4;i++)glow[i]=i==sel; open_=0;vis=true;cycling=hot; draw(); ShowWindow(cv.hwnd,SW_SHOW); SetForegroundWindow(cv.hwnd); animate(); if(live)SetTimer(cv.hwnd,3,700,nullptr); SetTimer(cv.hwnd,4,8000,nullptr); }
void panelNext(){ if(!vis){panelOpen(true);return;} sel=(sel+1)%4; animate(); if(sel!=app.current())SetTimer(cv.hwnd,2,1300,nullptr); else KillTimer(cv.hwnd,2); SetTimer(cv.hwnd,4,8000,nullptr); }
