/* RainChannels - the timing of the digital rain, free of any firmware headers
 * so it can be checked on a desktop (tools/rain_check.cpp).
 *
 * The sides show a fixed colour index map; only the palette is animated. The
 * 15 usable palette entries form 3 channels of 5 rows: entry 1 + channel * 5 +
 * row. A drop on a channel lights its rows one after the other, so all keys
 * mapped to that channel rain together.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#pragma once

#include <stdint.h>

struct RainChannels {
  static constexpr uint8_t channels = 3, rows = 5;
  static constexpr uint8_t frames_per_row = 2, decay_frames = 14;
  static constexpr uint8_t idle = 0xff;
  static constexpr uint8_t last = rows * frames_per_row + decay_frames;  // frame after which a drop is gone

  uint8_t phase[channels] = {idle, idle, idle};  // frames since the drop started

  // Advances one frame. An idle channel starts a drop when rnd() % chance == 0.
  // Returns true if the picture changed, i.e. something is or just was falling.
  template<typename Rnd>
  bool step(uint8_t chance, Rnd rnd) {
    bool changed = false;
    for (uint8_t &p : phase) {
      if (p == idle) {
        if (rnd() % chance != 0)
          continue;
        p = 0;
      } else if (++p > last) {
        p = idle;
      }
      changed = true;
    }
    return changed;
  }

  // Brightness 0..255 of one row of a channel; head is set while the drop's
  // head sits on that row. Behind the head the row fades out quadratically.
  uint8_t level(uint8_t channel, uint8_t row, bool &head) const {
    head       = false;
    uint8_t p  = phase[channel];
    uint8_t at = row * frames_per_row;
    if (p == idle || p < at)
      return 0;
    uint8_t t = p - at;
    if (t < frames_per_row) {
      head = true;
      return 255;
    }
    uint8_t gone = t - frames_per_row;
    if (gone >= decay_frames)
      return 0;
    uint16_t left = decay_frames - gone;
    return 255u * left * left / (decay_frames * decay_frames);
  }
};
