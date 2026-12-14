/* LEDEffect-DigitalRain-Defy - digital rain computed on the Neuron (see
 * SideCanvas and RainChannels). Needs the colour index map written once by
 * tools/rain_setup.py on the reserved layer.
 *
 * Focus, RAM only: rain.speed <ms per row>, rain.chance <n> (a resting channel
 * starts a drop with probability 1/n per frame), canvas.stats.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#pragma once

#include "SideCanvas.h"
#include "RainChannels.h"

namespace kaleidoscope {
namespace plugin {
class LEDDigitalRainDefy : public Plugin,
                           public LEDModeInterface {
 public:
  EventHandlerResult onSetup();
  EventHandlerResult onLEDModeChange();
  EventHandlerResult onFocusEvent(const char *command);

  class TransientLEDMode : public LEDMode {
   public:
    explicit TransientLEDMode(LEDDigitalRainDefy *parent) {}

    void update() final;

   protected:
    void onActivate(void) final;

   private:
    void paint();

    RainChannels rain_;
    uint32_t last_frame_ = 0;
  };

 private:
  static uint16_t speed_ms_;
  static uint8_t chance_;
};
}  // namespace plugin
}  // namespace kaleidoscope

extern kaleidoscope::plugin::LEDDigitalRainDefy LEDDigitalRainDefy;
