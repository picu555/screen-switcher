#pragma once
#include <winsock2.h>
#include <windows.h>
#include "core.h"
struct Screen{ bool available=false,active=false,primary=false,hdr=false; int w=0,h=0,hz=0; RECT rc{}; std::wstring name,gdi; };
struct State{ Screen s[2]; int setup=UNKNOWN; };
struct Thumb{ int w=0,h=0; std::vector<DWORD> px; };
struct Saved{ std::vector<DISPLAYCONFIG_PATH_INFO> p; std::vector<DISPLAYCONFIG_MODE_INFO> m; int demo=0; };
namespace display{
  extern bool demo;
  State query(Config&);
  Saved snapshot();
  bool restore(const Saved&);
  bool apply(Config&,int setup);
  bool extendAll();
  std::vector<int> rates(const Screen&);
  bool setRefresh(const Screen&,int wanted);
  Thumb capture(const Screen&,int role);
}
