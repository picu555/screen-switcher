#pragma once
#include "display.h"
#include <atomic>
#include <functional>
namespace tv{
  typedef std::function<bool()> Stop;
  struct Found{ std::string ip,mac; };
  std::vector<Found> discover(Stop);
  enum PairResult{ PAIRED, DENIED, NOANSWER };
  PairResult pair(const std::string& ip,std::string& key,std::string& shownInput,Stop); // shownInput: HDMI_n or empty
  enum WakeResult{ READY, NO_RESPONSE, REFUSED, CANCELLED };
  WakeResult prepare(Config&,Stop);   // turn on and pick the PC's input
}
