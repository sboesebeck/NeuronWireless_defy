/* SideCanvas - lets an effect computed on the Neuron animate the sides.
 *
 * This program is free software: you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation, version 3.
 */

#include "SideCanvas.h"
#include "LedModeSerializable-Layer.h"
#include "LED-Palette-Theme-Defy.h"

using namespace Communications_protocol;

namespace kaleidoscope {
namespace plugin {

uint8_t SideCanvas::owner_mode_  = 0xff;
bool SideCanvas::repaint_all_    = true;
cRGB SideCanvas::shown_[16]      = {};
uint32_t SideCanvas::sent        = 0;
uint32_t SideCanvas::rejected    = 0;
uint16_t SideCanvas::connects    = 0;
uint16_t SideCanvas::disconnects = 0;

void SideCanvas::watchLinks() {
  Communications.callbacks.bind(CONNECTED, [](Packet const &) { connects++; });
  Communications.callbacks.bind(DISCONNECTED, [](Packet const &) { disconnects++; });
}

void SideCanvas::send(Packet &packet) {
  sent++;
  if (!Communications.sendPacket(packet))
    rejected++;
}

void SideCanvas::begin() {
  owner_mode_  = ::LEDControl.get_mode_index();
  repaint_all_ = true;
}

void SideCanvas::paint(const cRGB palette[16]) {
  // The palette travels in the same three packets as in
  // LEDPaletteThemeDefy::updatePaletteCommunication (6, 6 and 4 colours), but
  // from RAM, so the stored palette is never touched.
  static const uint8_t first[] = {0, 6, 12, 16};
  bool any                     = false;
  for (uint8_t part = 0; part < 3; part++) {
    uint8_t from = first[part], bytes = (first[part + 1] - from) * sizeof(cRGB);
    if (!repaint_all_ && memcmp(&shown_[from], &palette[from], bytes) == 0)
      continue;
    memcpy(&shown_[from], &palette[from], bytes);

    Packet packet{};
    packet.header.device  = UNKNOWN;
    packet.header.command = PALETTE_COLORS;
    packet.header.size    = bytes;
    packet.data[0]        = from;
    memcpy(&packet.data[1], &palette[from], bytes);
    send(packet);
    any = true;
  }
  repaint_all_ = false;
  if (!any)
    return;

  // The sides paint a layer once and then go idle, so a new palette only shows
  // after the mode is sent again. This also selects the reserved layer without
  // touching the active keymap layer. (sendLedMode() spelled out for the count.)
  ledModeSerializableLayer.layer      = layer;
  ledModeSerializableLayer.fade_is_on = false;
  Packet packet{};
  packet.header.command = MODE_LED;
  packet.header.size    = ledModeSerializableLayer.serialize(packet.data);
  send(packet);
}

void SideCanvas::endIfLeft() {
  if (owner_mode_ == 0xff || ::LEDControl.get_mode_index() == owner_mode_)
    return;

  owner_mode_ = 0xff;
  Packet packet{};
  packet.header.device = UNKNOWN;
  LEDPaletteThemeDefy::updatePaletteCommunication(packet);
  // The new mode was activated before the hook ran, so the sides drew it with
  // the canvas palette and went idle. Activate it again now the palette is back.
  ::LEDControl.refreshAll();
}

}  // namespace plugin
}  // namespace kaleidoscope
