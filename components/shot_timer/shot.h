#pragma once
// The shot, without a screen or ESPHome: what Home Assistant said last, and how many seconds that makes now.
#include <cstdint>
#include <cstdio>
#include <string>

namespace esphome::shot_timer {

// Days since 1970 of a civil date (Howard Hinnant's days_from_civil).
inline int32_t civil_days(int year, unsigned month, unsigned day) {
  year -= month <= 2;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(year - era * 400);
  const unsigned doy = (153 * (month > 2 ? month - 3 : month + 9) + 2) / 5 + day - 1;
  return era * 146097 + static_cast<int32_t>(yoe * 365 + yoe / 4 - yoe / 100 + doy) - 719468;
}

// A timestamp sensor's state, "2026-12-28T07:12:00+00:00", as seconds since 1970; 0 for "unavailable" and the like.
inline uint32_t moment_of(const std::string &text) {
  int y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0;
  if (text.size() < 19 || sscanf(text.c_str(), "%4d-%2d-%2d%*c%2d:%2d:%2d", &y, &mo, &d, &h, &mi, &s) != 6) return 0;
  if (mo < 1 || mo > 12 || d < 1 || d > 31) return 0;
  long offset = 0;
  const size_t zone = text.find_first_of("+-", 19);
  if (zone != std::string::npos) {
    int oh = 0, om = 0;
    if (sscanf(text.c_str() + zone + 1, "%2d:%2d", &oh, &om) >= 1)
      offset = (oh * 3600L + om * 60L) * (text[zone] == '-' ? -1 : 1);
  }
  const long long epoch = civil_days(y, mo, d) * 86400LL + h * 3600LL + mi * 60LL + s - offset;
  return epoch > 0 ? static_cast<uint32_t>(epoch) : 0;
}

class Shot {
 public:
  // Longer than this is no shot: the end never came (Home Assistant went away in the middle of one).
  static constexpr int LONGEST = 600;

  // The sensor's new state. True when a shot began with it. The sensor holds the start while coffee runs and is
  // unavailable otherwise; a start that is corrected during a shot (Bluetooth does) is the same shot.
  bool hear(const std::string &state, uint32_t now) {
    const uint32_t start = moment_of(state);
    if (!start) {
      if (running_) last_ = seconds(now);
      running_ = false;
      return false;
    }
    const bool began = !running_;
    running_ = true;
    start_ = start;
    return began && seconds(now) >= 0;
  }

  // What to show: the seconds of the shot that runs, else of the last one; -1 while there is none.
  int seconds(uint32_t now) const {
    if (!running_) return last_;
    if (!now) return -1;                 // the screen's clock is not set yet
    if (now <= start_) return 0;         // the clocks differ by a moment
    return now - start_ > LONGEST ? -1 : static_cast<int>(now - start_);
  }
  bool running(uint32_t now) const { return running_ && seconds(now) >= 0; }

 private:
  bool running_ = false;
  uint32_t start_ = 0;
  int last_ = -1;
};

}  // namespace esphome::shot_timer
