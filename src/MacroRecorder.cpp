/* MacroRecorder - records what the keyboard sends and plays it back.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#include "MacroRecorder.h"
#include "Kaleidoscope-FocusSerial.h"
#include "KeyboardioHID.h"

namespace kaleidoscope {
namespace plugin {

uint8_t MacroRecorder::code_[max_steps];
uint8_t MacroRecorder::down_[(max_steps + 7) / 8];
uint8_t MacroRecorder::held_[32];
uint8_t MacroRecorder::steps_       = 0;
bool MacroRecorder::recording_      = false;
bool MacroRecorder::playing_        = false;
bool MacroRecorder::resync_         = false;
uint8_t MacroRecorder::interval_ms_ = 10;

static const uint8_t first_key = 0x04, first_modifier = 0xE0, last_modifier = 0xE7;

// Was this key code down in the report that was just sent? It has to be the
// sent one: modifiers attached to a key, like the shift in LSHIFT(Key_9), are
// only added inside sendReport(), so the report in the making does not have them.
static bool inReport(uint8_t code) {
  auto &keyboard = Runtime.hid().keyboard();
  if (code >= first_modifier)
    return keyboard.wasModifierKeyActive(Key(code, 0));
  return keyboard.getProtocol() == HID_BOOT_PROTOCOL ? BootKeyboard.wasKeyPressed(code) : Keyboard.wasKeyPressed(code);
}

void MacroRecorder::add(uint8_t code, bool down) {
  if (steps_ == max_steps) {  // full: keep what fits, play() releases what is still down
    recording_ = false;
    return;
  }
  code_[steps_] = code;
  if (down)
    down_[steps_ / 8] |= 1 << (steps_ % 8);
  else
    down_[steps_ / 8] &= ~(1 << (steps_ % 8));
  steps_++;
}

void MacroRecorder::watchReport() {
  if (!recording_ || playing_)
    return;

  // Four passes, because playback sends one report per step and has to put the
  // changes of a single report in an order that types the same thing: keys up,
  // modifiers up, modifiers down, keys down. So LSHIFT(Key_9) gets its shift
  // before the 9, and rolling from a shifted key onto a plain one loses the
  // shift before the plain key goes down.
  for (uint8_t pass = 0; pass < 4 && recording_; pass++) {
    bool modifiers = pass == 1 || pass == 2;
    bool downs     = pass >= 2;
    for (uint16_t code = modifiers ? first_modifier : first_key; code <= (modifiers ? last_modifier : first_modifier - 1); code++) {
      bool now = inReport(code);
      bool was = held_[code / 8] >> (code % 8) & 1;
      if (now == was || now != downs)
        continue;
      if (now)
        held_[code / 8] |= 1 << (code % 8);
      else
        held_[code / 8] &= ~(1 << (code % 8));
      if (!resync_)  // the first look only notes what is already held
        add(code, now);
    }
  }
  resync_ = false;
}

void MacroRecorder::play() {
  playing_ = true;
  auto &keyboard = Runtime.hid().keyboard();
  keyboard.releaseAllKeys();
  for (uint8_t i = 0; i < steps_; i++) {
    if (down_[i / 8] >> (i % 8) & 1)
      keyboard.pressRawKey(Key(code_[i], 0));
    else
      keyboard.releaseRawKey(Key(code_[i], 0));
    keyboard.sendReport();
    delay(interval_ms_);
  }
  // A recording stopped in the middle of a chord must not leave keys down.
  keyboard.releaseAllKeys();
  keyboard.sendReport();
  playing_ = false;
}

EventHandlerResult MacroRecorder::onKeyswitchEvent(Key &mappedKey, KeyAddr key_addr, uint8_t keyState) {
  if (mappedKey == Key_MacroRecord) {
    if (keyToggledOn(keyState) && !playing_) {
      recording_ = !recording_;
      if (recording_) {
        steps_  = 0;
        resync_ = true;
        memset(held_, 0, sizeof(held_));
      }
    }
    return EventHandlerResult::EVENT_CONSUMED;
  }

  if (mappedKey == Key_MacroPlay) {
    if (keyToggledOn(keyState) && !playing_) {
      if (recording_)
        recording_ = false;  // play during a recording just ends the recording
      else
        play();
    }
    return EventHandlerResult::EVENT_CONSUMED;
  }

  return EventHandlerResult::OK;
}

EventHandlerResult MacroRecorder::onFocusEvent(const char *command) {
  if (::Focus.handleHelp(command, "recorder.interval\nrecorder.state"))
    return EventHandlerResult::OK;

  if (strcmp(command, "recorder.state") == 0) {
    ::Focus.send(uint8_t(recording_), steps_);  // recording now, steps stored
  } else if (strcmp(command, "recorder.interval") == 0) {
    if (::Focus.isEOL()) {
      ::Focus.send(interval_ms_);
    } else {
      ::Focus.read(interval_ms_);
    }
  } else {
    return EventHandlerResult::OK;
  }
  return EventHandlerResult::EVENT_CONSUMED;
}

}  // namespace plugin
}  // namespace kaleidoscope

kaleidoscope::plugin::MacroRecorder MacroRecorder;
kaleidoscope::plugin::MacroRecorderTap MacroRecorderTap;
