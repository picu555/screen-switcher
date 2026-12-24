#pragma once
#include "gfx.h"
#include "tv.h"
enum { WM_TRAY=WM_APP+1, WM_BUBBLE, WM_SWITCHED, WM_THUMBS, WM_TVMSG, WM_TVDONE, WM_ASKKEEP, WM_SHOWAPP };
struct App{ HWND main=nullptr; Config cfg; State st; Thumb thumb[2]; bool hkBad[HK_COUNT]{}; std::wstring tvStatus; bool tvBusy=false; };
extern App app;
void save(); void registerHotkeys(bool on); void startSwitch(int setup); void rescue(); void setStartup(bool on); void setupTv(); void refreshState(); std::wstring hotkeyName(Hotkey);
float scaleFor(HMONITOR,float designHeight,float monitorShare,float tvShare); // sizes a window by which screen it is on
std::wstring describe(int role,bool withSize);
// panel
void panelInit(); void panelOpen(bool fromHotkey); void panelNext(); bool panelVisible(); void panelClose(); void panelThumbs();
// bubble
void bubbleShow(int icon,const std::wstring&text,int ms,bool spin=false); void bubbleAsk(int seconds); void bubbleHide(); void bubbleRecenter();
// taskbar label
void labelInit(); void labelRefresh(); void trayMenu();
// settings
void settingsOpen(); void settingsRedraw(); int askPlug(const std::string&shown);
