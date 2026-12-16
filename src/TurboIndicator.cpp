/* TurboIndicator - shows that Turbo is on by swapping one palette colour.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#include "TurboIndicator.h"
#include "Kaleidoscope-Turbo.h"
#include "MacroRecorder.h"
#include "Kaleidoscope-FocusSerial.h"
#include "LED-Palette-Theme-Defy.h"
#include "Communications.h"

using namespace Communications_protocol;

namespace kaleidoscope {
namespace plugin {

uint8_t TurboIndicator::slot_ = 14;  // counted from 0; Bazecor shows this one as colour 15 of 16
cRGB TurboIndicator::color_   = {255, 0, 0, 0};
bool TurboIndicator::shown_   = false;

// Sends the slot's colour for the given state. Only the layer mode (mode 0)
// shows the stored palette; other modes own the palette or ignore it.
void TurboIndicator::show(bool on) {
  shown_ = on;
  if (::LEDControl.get_mode_index() != 0)
    return;

  cRGB color = on ? color_ : LEDPaletteThemeDefy::lookupPaletteColor(slot_);
  Packet packet{};
  packet.header.device  = UNKNOWN;
  packet.header.command = PALETTE_COLORS;
  packet.header.size    = sizeof(cRGB);  // same convention as LEDPaletteThemeDefy: count without the index byte
  packet.data[0]        = slot_;
  memcpy(&packet.data[1], &color, sizeof(cRGB));
  Communications.sendPacket(packet);
  // The sides paint a layer once and then go idle; activate the mode again to redraw.
  ::LEDControl.refreshAll();
}

EventHandlerResult TurboIndicator::afterEachCycle() {
  // The same light also says "recording", but blinking: turbo is steady. That
  // costs about three palette packets per second while a recording runs.
  bool on = ::Turbo.active() || (MacroRecorder::recording() && Runtime.millisAtCycleStart() / 300 % 2 == 0);
  if (on != shown_)
    show(on);
  return EventHandlerResult::OK;
}

EventHandlerResult TurboIndicator::onLEDModeChange() {
  // Coming back to the layer mode, or the sides just got the stored palette
  // again after a reconnect: put the indicator back.
  if (shown_)
    show(true);
  return EventHandlerResult::OK;
}

EventHandlerResult TurboIndicator::onFocusEvent(const char *command) {
  if (::Focus.handleHelp(command, "turbo.palette\nturbo.state"))
    return EventHandlerResult::OK;

  if (strcmp(command, "turbo.state") == 0) {
    ::Focus.send(uint8_t(::Turbo.active()));
  } else if (strcmp(command, "turbo.palette") == 0) {
    if (::Focus.isEOL()) {
      ::Focus.send(slot_, color_.r, color_.g, color_.b);
    } else {
      bool was_on = shown_;
      if (was_on)
        show(false);  // give the old slot its stored colour back
      uint8_t slot;
      ::Focus.read(slot);
      ::Focus.read(color_.r);
      ::Focus.read(color_.g);
      ::Focus.read(color_.b);
      slot_ = slot > 15 ? 15 : slot;
      if (was_on)
        show(true);
    }
  } else {
    return EventHandlerResult::OK;
  }
  return EventHandlerResult::EVENT_CONSUMED;
}

}  // namespace plugin
}  // namespace kaleidoscope

kaleidoscope::plugin::TurboIndicator TurboIndicator;
