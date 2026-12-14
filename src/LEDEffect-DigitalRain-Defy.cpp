/* LEDEffect-DigitalRain-Defy - digital rain computed on the Neuron.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#include "LEDEffect-DigitalRain-Defy.h"
#include "Kaleidoscope-FocusSerial.h"

namespace kaleidoscope {
namespace plugin {

uint16_t LEDDigitalRainDefy::speed_ms_ = 140;
uint8_t LEDDigitalRainDefy::chance_    = 14;

static uint16_t rnd() {
  static uint16_t s = 0xACE1;
  s ^= s << 7;
  s ^= s >> 9;
  s ^= s << 8;
  return s;
}

// Entry 0 stays black; a drop's head is whitish, its tail green.
void LEDDigitalRainDefy::TransientLEDMode::paint() {
  cRGB palette[16] = {};
  for (uint8_t channel = 0; channel < RainChannels::channels; channel++) {
    for (uint8_t row = 0; row < RainChannels::rows; row++) {
      bool head;
      uint8_t level                                     = rain_.level(channel, row, head);
      palette[1 + channel * RainChannels::rows + row] = head ? cRGB{180, 255, 180, 0} : cRGB{0, level, 0, 0};
    }
  }
  SideCanvas::paint(palette);
}

void LEDDigitalRainDefy::TransientLEDMode::onActivate(void) {
  rain_       = RainChannels();
  last_frame_ = Runtime.millisAtCycleStart();
  SideCanvas::begin();
  paint();
}

void LEDDigitalRainDefy::TransientLEDMode::update(void) {
  // No point in spending radio time while the LEDs are switched off.
  if (!::LEDControl.isEnabled())
    return;

  // update() only runs every 32 ms, so the frame clock advances by its period
  // instead of snapping to now, which keeps the average.
  uint16_t frame_ms = speed_ms_ / RainChannels::frames_per_row;
  uint32_t now      = Runtime.millisAtCycleStart();
  if (now - last_frame_ > 4u * frame_ms)
    last_frame_ = now - frame_ms;
  if (now - last_frame_ < frame_ms)
    return;
  last_frame_ += frame_ms;

  if (rain_.step(chance_, rnd))
    paint();
}

EventHandlerResult LEDDigitalRainDefy::onSetup() {
  SideCanvas::watchLinks();
  return EventHandlerResult::OK;
}

EventHandlerResult LEDDigitalRainDefy::onLEDModeChange() {
  SideCanvas::endIfLeft();
  return EventHandlerResult::OK;
}

EventHandlerResult LEDDigitalRainDefy::onFocusEvent(const char *command) {
  if (::Focus.handleHelp(command, "rain.speed\nrain.chance\ncanvas.stats"))
    return EventHandlerResult::OK;

  if (strcmp(command, "canvas.stats") == 0) {
    // sent, rejected, LEDs enabled, left and right link device (0 = not listed),
    // connect and disconnect events since boot
    auto const &scanner = Runtime.device().keyScanner();
    ::Focus.send(SideCanvas::sent, SideCanvas::rejected, uint8_t(::LEDControl.isEnabled()),
                 uint8_t(scanner.leftHandDevice()), uint8_t(scanner.rightHandDevice()),
                 SideCanvas::connects, SideCanvas::disconnects);
  } else if (strcmp(command, "rain.speed") == 0) {
    if (::Focus.isEOL()) {
      ::Focus.send(speed_ms_);
    } else {
      uint16_t v;
      ::Focus.read(v);
      speed_ms_ = v < 70 ? 70 : v;  // below that the frames outrun the 32 ms update tick
    }
  } else if (strcmp(command, "rain.chance") == 0) {
    if (::Focus.isEOL()) {
      ::Focus.send(chance_);
    } else {
      uint8_t v;
      ::Focus.read(v);
      chance_ = v < 1 ? 1 : v;
    }
  } else {
    return EventHandlerResult::OK;
  }
  return EventHandlerResult::EVENT_CONSUMED;
}

}  // namespace plugin
}  // namespace kaleidoscope

kaleidoscope::plugin::LEDDigitalRainDefy LEDDigitalRainDefy;
