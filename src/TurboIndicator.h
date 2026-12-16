/* TurboIndicator - shows that Turbo is on by swapping one palette colour.
 *
 * Colour the Turbo key with one reserved palette slot in Bazecor; while Turbo
 * is on, the sides get a different colour for that slot. Only a palette packet
 * is sent, never a colour index map (see SideCanvas.h for why). Visible in the
 * layer mode only. The same slot blinks while MacroRecorder is recording.
 *
 * Focus, RAM only: turbo.palette <slot 0..15> <r> <g> <b>, turbo.state.
 * Slots count from 0 here; Bazecor numbers the same colours 1..16.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#pragma once

#include "Kaleidoscope-LEDControl.h"

namespace kaleidoscope {
namespace plugin {
class TurboIndicator : public Plugin {
 public:
  EventHandlerResult afterEachCycle();
  EventHandlerResult onLEDModeChange();
  EventHandlerResult onFocusEvent(const char *command);

 private:
  static uint8_t slot_;
  static cRGB color_;
  static bool shown_;
  static void show(bool on);
};
}  // namespace plugin
}  // namespace kaleidoscope

extern kaleidoscope::plugin::TurboIndicator TurboIndicator;
