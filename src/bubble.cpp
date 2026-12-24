#include "app.h"
#include <cmath>
using namespace std;
static Canvas cv; static wstring txt; static int ico,left_; static bool spin,ask,shown; static float a,target; static DWORD hideAt; static int px,py; static float W; static int scrW,scrH; static const float H=56,M=20;
static LRESULT CALLBACK proc(HWND,UINT,WPARAM,LPARAM);
static void unkey(){ if(cv.hwnd){UnregisterHotKey(cv.hwnd,1);UnregisterHotKey(cv.hwnd,2);} }
static void place(){ if(!cv.hwnd){WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"ScreenSwitcherBubble";RegisterClassW(&c);cv.hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,c.lpszClassName,L"Screen Switcher message",WS_POPUP,0,0,1,1,nullptr,nullptr,c.hInstance,nullptr);}
  HMONITOR m=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);MONITORINFO mi{sizeof mi};GetMonitorInfoW(m,&mi); scrW=GetSystemMetrics(SM_CXSCREEN);scrH=GetSystemMetrics(SM_CYSCREEN); float s=scaleFor(m,H,.054f,.068f); if(!cv.rt)cv.size(100,H+2*M,s); W=cv.width(txt,17,true)+86; cv.size(W+2*M,H+2*M,s); px=(mi.rcWork.left+mi.rcWork.right-cv.pw)/2; py=mi.rcWork.bottom-(int)((mi.rcWork.bottom-mi.rcWork.top)*.16f)-cv.ph; }
static void draw(){ if(scrW!=GetSystemMetrics(SM_CXSCREEN)||scrH!=GetSystemMetrics(SM_CYSCREEN)){refreshState();place();} // the main screen just changed
  if(!cv.begin())return; float e=1-pow(1-a,3.f); cv.xf(1,0,0,0,(1-e)*12); for(int i=0;i<8;i++)cv.fill(rf(M-8+i,M-5+i,W+16-2*i,H+18-2*i),32-i*.5f,col(0,.03f)); RF p=rf(M,M,W,H); cv.fill(p,28,col(0x1b1b24,.94f)); cv.stroke(rf(M+.5f,M+.5f,W-1,H-1),27.5f,col(0xffffff,.18f));
  float ix=M+32,iy=M+H/2; if(spin){ float t=GetTickCount()%900/900.f; for(int i=0;i<8;i++){float q=i/8.f*6.2832f,al=fmod(i/8.f-t+1,1.f);cv.line(ix+cos(q)*6,iy+sin(q)*6,ix+cos(q)*10,iy+sin(q)*10,col(0xffffff,.2f+.8f*al),2);} } else cv.icon(ico,ix,iy,24,ico==3?col(0x5DCAA5):ico==4?col(0xFAC775):col(0xffffff)); cv.text(txt,rf(M+56,M,W-56-24,H-1),17,col(0xffffff),-1,true); cv.end(px,py,e); }
static void go(){ a=shown?a:0;target=1; draw(); ShowWindow(cv.hwnd,ask?SW_SHOW:SW_SHOWNOACTIVATE); SetWindowPos(cv.hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); shown=true; SetTimer(cv.hwnd,1,15,nullptr); }
void bubbleShow(int i,const wstring&t,int ms,bool sp){ KillTimer(cv.hwnd,2);unkey();ask=false;ico=i;txt=t;spin=sp;hideAt=ms?GetTickCount()+ms:0;place();go(); }
static wstring askText(){return L"Can you see this? Click here or press Enter to keep it  ("+to_wstring(left_)+L")";}
void bubbleAsk(int s){ left_=s;ask=true;spin=false;ico=1;hideAt=0;txt=askText();place();go();SetForegroundWindow(cv.hwnd);SetTimer(cv.hwnd,2,1000,nullptr);RegisterHotKey(cv.hwnd,1,0,VK_RETURN);RegisterHotKey(cv.hwnd,2,0,VK_ESCAPE); }
void bubbleRecenter(){ if(shown){place();draw();} }
void bubbleHide(){ target=0; if(cv.hwnd){KillTimer(cv.hwnd,2);SetTimer(cv.hwnd,1,15,nullptr);} }
static void answer(bool keep){ if(!ask)return; ask=false;unkey();KillTimer(cv.hwnd,2);PostMessageW(app.main,WM_ASKKEEP,keep,0); }
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){ if(m==WM_TIMER){ if(w==2){ if(--left_<=0)answer(false); else {txt=askText();draw();} } else { if(hideAt&&(int)(GetTickCount()-hideAt)>=0){target=0;hideAt=0;} float o=a; a=target>a?min(target,a+.09f):max(target,a-.07f); if(a!=o||spin)draw(); if(a<=0&&target<=0){shown=false;ShowWindow(h,SW_HIDE);KillTimer(h,1);} else if(a==target&&!spin&&!hideAt)KillTimer(h,1); } return 0; }
  if(m==WM_HOTKEY){answer(w==1);return 0;}
  if(ask&&(m==WM_LBUTTONUP||(m==WM_KEYDOWN&&(w==VK_RETURN||w==VK_SPACE)))){answer(true);return 0;} if(ask&&m==WM_KEYDOWN&&w==VK_ESCAPE){answer(false);return 0;} if(m==WM_SETCURSOR){SetCursor(LoadCursor(nullptr,ask?IDC_HAND:IDC_ARROW));return TRUE;} return DefWindowProcW(h,m,w,l); }
