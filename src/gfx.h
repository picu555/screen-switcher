#pragma once
#include "display.h"
#include <d2d1.h>
#include <dwrite.h>
#include <memory>
#include <string>
typedef D2D1_RECT_F RF;
inline RF rf(float x,float y,float w,float h){return D2D1::RectF(x,y,x+w,y+h);}
inline bool in(const RF&r,float x,float y){return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;}
inline D2D1_COLOR_F col(unsigned rgb,float a=1){return D2D1::ColorF(rgb,a);}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
bool gfxInit();
// A see-through window that we paint ourselves. All drawing is in design units; scale turns them into pixels.
struct Canvas{
  HWND hwnd=nullptr; int pw=0,ph=0; float scale=1; HDC dc=nullptr; HBITMAP bmp=nullptr; void*bits=nullptr; ID2D1DCRenderTarget*rt=nullptr; ID2D1SolidColorBrush*br=nullptr;
  ~Canvas(){drop();}
  void drop();
  bool size(float w,float h,float s);
  bool begin(); void end(int x,int y,float alpha); bool endRaw();
  void xf(float s=1,float cx=0,float cy=0,float dx=0,float dy=0);
  void fill(RF r,float rad,D2D1_COLOR_F c); void stroke(RF r,float rad,D2D1_COLOR_F c,float w=1); void line(float x,float y,float x2,float y2,D2D1_COLOR_F c,float w);
  void text(const std::wstring&s,RF r,float size,D2D1_COLOR_F c,int align=1,bool bold=false); // -1 left, 0/1 center, 2 right
  float width(const std::wstring&s,float size,bool bold=false);
  ID2D1Bitmap* bitmap(const Thumb&t); void image(ID2D1Bitmap*b,RF r,float rad,float alpha=1);
  void icon(int kind,float cx,float cy,float s,D2D1_COLOR_F c); // 0 monitor 1 tv 2 both 3 check 4 warning 5 close 6 gear
};
Thumb frosted(RECT r); // blurred copy of what is behind a window
HICON trayIcon(int kind,int px,bool lightBar);
float dpiAt(HMONITOR m);
