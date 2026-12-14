/* LEDEffect-BreatheColor-Defy - the sides' own breathe effect with a colour
 * that can be set over Focus (breathe.color <hue> <saturation>, RAM only).
 *
 * Dygma ships the effect in the side firmware and a plugin for it in
 * NeuronLedLibrary, but does not register it; that plugin fixes the colour at
 * compile time, hence this small one.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#pragma once

#include "Kaleidoscope-LEDControl.h"
#include "LedModeSerializable-Breathe.h"
#include "LedModeCommunication.h"

namespace kaleidoscope {
namespace plugin {
class LEDBreatheColorDefy : public Plugin,
                            public LEDModeInterface,
                            public LedModeCommunication {
 public:
  EventHandlerResult onFocusEvent(const char *command);

  class TransientLEDMode : public LEDMode {
   public:
    explicit TransientLEDMode(LEDBreatheColorDefy *parent) {}

   protected:
    void onActivate(void) final;
  };

 private:
  static uint8_t hue_, saturation_;  // one byte each on the wire
  static uint8_t mode_index_;
};
}  // namespace plugin
}  // namespace kaleidoscope

extern kaleidoscope::plugin::LEDBreatheColorDefy LEDBreatheColorDefy;
