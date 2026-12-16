/* MacroRecorder - records what the keyboard sends and plays it back.
 *
 * Key_MacroRecord (0xD464) starts recording, pressing it again stops.
 * Key_MacroPlay (0xD465) plays the recording, or ends a running recording. One recording, kept in RAM only,
 * so it is gone after a power cycle. Played back with a fixed interval between
 * steps rather than the original timing.
 *
 * Recorded are the changes in the keyboard HID report, i.e. exactly the key
 * codes and modifiers the computer gets, whatever produced them (plain keys,
 * superkeys, tap/hold, one-shot, macros). Listening to key events instead does
 * not work here: the superkeys timeline consumes ordinary key presses and
 * re-injects them later. Not recorded: mouse, media keys, layer changes.
 *
 * Two plugins because the hooks need two places in the plugin list:
 * MacroRecorder next to Turbo, ahead of keyRoleManager, so it sees its own
 * two keys; MacroRecorderTap near the end, so every plugin has had its say on
 * the report that was sent in this cycle.
 *
 * Focus, RAM only: recorder.interval <ms>, recorder.state.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#pragma once

#include "Kaleidoscope.h"
#include "Kaleidoscope-Ranges.h"

#define Key_MacroRecord Key(kaleidoscope::ranges::SAFE_START)
#define Key_MacroPlay   Key(kaleidoscope::ranges::SAFE_START + 1)

namespace kaleidoscope {
namespace plugin {
class MacroRecorder : public Plugin {
 public:
  static constexpr uint8_t max_steps = 160;  // one step per key code going down or up

  EventHandlerResult onKeyswitchEvent(Key &mappedKey, KeyAddr key_addr, uint8_t keyState);
  EventHandlerResult onFocusEvent(const char *command);

  static bool recording() { return recording_; }
  static void watchReport();  // called by MacroRecorderTap once per cycle, after the report went out

 private:
  static uint8_t code_[max_steps];            // HID key code, modifiers included (0xE0..0xE7)
  static uint8_t down_[(max_steps + 7) / 8];  // one bit per step: press or release
  static uint8_t held_[32];                   // one bit per key code: down in the last report seen
  static uint8_t steps_;
  static bool recording_, playing_, resync_;
  static uint8_t interval_ms_;
  static void play();
  static void add(uint8_t code, bool down);
};

class MacroRecorderTap : public Plugin {
 public:
  EventHandlerResult afterEachCycle() {
    MacroRecorder::watchReport();
    return EventHandlerResult::OK;
  }
};
}  // namespace plugin
}  // namespace kaleidoscope

extern kaleidoscope::plugin::MacroRecorder MacroRecorder;
extern kaleidoscope::plugin::MacroRecorderTap MacroRecorderTap;
