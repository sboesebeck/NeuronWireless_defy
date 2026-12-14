/* LEDEffect-BreatheColor-Defy - breathe effect with a colour set over Focus.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#include "LEDEffect-BreatheColor-Defy.h"
#include "Kaleidoscope-FocusSerial.h"

namespace kaleidoscope {
namespace plugin {

uint8_t LEDBreatheColorDefy::hue_        = 170;
uint8_t LEDBreatheColorDefy::saturation_ = 255;
uint8_t LEDBreatheColorDefy::mode_index_ = 0xff;

void LEDBreatheColorDefy::TransientLEDMode::onActivate(void) {
  mode_index_                                        = ::LEDControl.get_mode_index();
  ledModeSerializableBreathe.breatheHue              = hue_;
  ledModeSerializableBreathe.breatheSaturation       = saturation_;
  ledModeSerializableBreathe.base_settings.delay_ms  = 50;
  sendLedMode(ledModeSerializableBreathe);
}

EventHandlerResult LEDBreatheColorDefy::onFocusEvent(const char *command) {
  const char *cmd = "breathe.color";
  if (::Focus.handleHelp(command, cmd))
    return EventHandlerResult::OK;
  if (strcmp(command, cmd) != 0)
    return EventHandlerResult::OK;

  if (::Focus.isEOL()) {
    ::Focus.send(hue_, saturation_);
  } else {
    ::Focus.read(hue_);
    ::Focus.read(saturation_);
    if (::LEDControl.get_mode_index() == mode_index_)
      ::LEDControl.refreshAll();  // show the new colour right away
  }
  return EventHandlerResult::EVENT_CONSUMED;
}

}  // namespace plugin
}  // namespace kaleidoscope

kaleidoscope::plugin::LEDBreatheColorDefy LEDBreatheColorDefy;
