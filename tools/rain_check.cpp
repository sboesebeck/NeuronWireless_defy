// Desktop self-check of the rain timing (src/RainChannels.h).
// c++ -std=c++17 -o /tmp/rain_check tools/rain_check.cpp && /tmp/rain_check
#include "../src/RainChannels.h"
#include <cassert>
#include <cstdio>

int main() {
  using R = RainChannels;
  // one drop: the head walks down a row every frames_per_row frames, each row
  // then fades without ever getting brighter, and the channel ends up idle
  R r;
  int forced = 0;
  assert(r.step(1, [] { return 0; }));  // chance 1: every channel starts
  for (int f = 0; f <= R::last; f++) {
    for (int row = 0; row < R::rows; row++) {
      bool head;
      uint8_t lvl = r.level(0, row, head);
      assert(head == (f / R::frames_per_row == row));
      if (f < row * R::frames_per_row) assert(lvl == 0);
      R next = r;
      bool nh;
      next.step(255, [] { return 1; });  // never starts a new drop
      if (!head && next.phase[0] != R::idle) assert(next.level(0, row, nh) <= lvl || nh);
    }
    bool more = r.step(255, [] { return 1; });
    assert(more);  // the frame that clears the last row still counts as a change
    forced++;
  }
  for (uint8_t p : r.phase) assert(p == R::idle);
  bool head;
  for (int row = 0; row < R::rows; row++) assert(r.level(0, row, head) == 0 && !head);
  assert(!r.step(255, [] { return 1; }));  // idle and no start: nothing to send

  // random run: channels are independent and spend a sensible share of time idle
  unsigned s = 12345, busy = 0, frames = 20000, starts = 0;
  auto rnd  = [&] { s = s * 1103515245u + 12345u; return (s >> 16) & 0x7fff; };
  R q;
  for (unsigned f = 0; f < frames; f++) {
    uint8_t before = q.phase[1];
    q.step(14, rnd);
    busy += q.phase[1] != R::idle;
    starts += before == R::idle && q.phase[1] == 0;
  }
  assert(starts > 200 && busy > frames / 4 && busy < frames * 9 / 10);
  printf("rain channels ok: one drop lasts %d frames, channel busy %u%% of the time at chance 14\n", forced, busy * 100 / frames);
}
