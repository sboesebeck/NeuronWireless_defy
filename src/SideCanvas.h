/* SideCanvas - lets an effect computed on the Neuron animate the sides.
 *
 * The sides cannot be taught a new effect without their firmware, so effects
 * built on this reuse their layer mode: the sides show the stored colour index
 * map of one reserved layer, and the Neuron animates the 16 palette colours
 * underneath it. Nothing here is written to storage.
 *
 * Only the palette may be animated. Sending a colour index map per frame was
 * tried and makes the sides drop off the link every few hundred packets (their
 * handler appends a layer on every LAYER_*_COLORS packet), which loses keys.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#pragma once

#include "Kaleidoscope-LEDControl.h"
#include "LedModeSerializable.h"
#include "LedModeCommunication.h"

namespace kaleidoscope {
namespace plugin {
class SideCanvas : public LedModeCommunication {
 public:
  static constexpr uint8_t layer = 9;  // layer whose stored colours the sides show (layer 10 in Bazecor)

  // Call from onActivate: remembers which LED mode owns the canvas.
  static void begin();
  // Sends the parts of the palette that changed since the last call and has the
  // sides redraw. Sends nothing if nothing changed.
  static void paint(const cRGB palette[16]);
  // Call from the owning plugin's onLEDModeChange: gives the sides the user's
  // palette back once another mode has taken over.
  static void endIfLeft();

  // Diagnostics (canvas.stats): packets handed to the link, packets it refused
  // (a side's 128 packet send queue was full), link events seen since boot.
  static uint32_t sent, rejected;
  static uint16_t connects, disconnects;
  static void watchLinks();  // call once from a plugin's onSetup

 private:
  static uint8_t owner_mode_;
  static bool repaint_all_;
  static cRGB shown_[16];
  static void send(Communications_protocol::Packet &packet);
};
}  // namespace plugin
}  // namespace kaleidoscope
