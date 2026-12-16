# Custom additions on top of Defy_v2.6.0

A few things I added to the wireless Neuron firmware for my own Defy. Based on tag
`Defy_v2.6.0`. Nothing here adds an EEPROM slice, so settings and Bazecor backups stay
compatible with the stock firmware.

It needs the matching Kaleidoscope branch:
https://github.com/sboesebeck/Kaleidoscope-Dygma/tree/defy-turbo-rain-mouse
(three small commits on top of `9b1fc45`). Check it out in `libraries/Kaleidoscope`.

## What it adds

| Feature | How to use it |
|---|---|
| Turbo key | Custom keycode `0xD15B` (type `D15B` in Bazecor's custom keycode dialog) |
| Turbo indicator | While turbo is on, one palette colour is swapped. Colour the turbo key with palette colour 15 of 16 in Bazecor. `turbo.palette <slot> <r> <g> <b>` (slot counted from 0, default `14 255 0 0`), `turbo.state` |
| Mouse gears | `0x5081` = faster, `0x5082` = slower while held (type `5081` / `5082` in Bazecor). `mouse.boost <1-8>` (default 2), `mouse.slow <1-8>` (default 4) |
| Macro recorder | `0xD464` starts and stops recording, `0xD465` plays it (or ends a running recording). One macro, RAM only, up to 160 steps. While recording, the turbo indicator colour blinks. `recorder.interval <ms>` (default 10), `recorder.state` |
| Digital rain | `led.mode 11`. `rain.speed <ms per row>` (default 140), `rain.chance <n>` (default 14, higher = fewer drops) |
| Breathe with a colour | `led.mode 12`. `breathe.color <hue 0-255> <saturation 0-255>` (0 red, 85 green, 170 blue) |
| Link counters | `canvas.stats`: packets sent, packets refused, LEDs enabled, left link, right link, CONNECTED count, DISCONNECTED count |

All Focus values above live in RAM only. Modes 11 and 12 are left out of the next/prev
LED effect cycle and can only be selected by number.

## Digital rain setup

The rain shows the stored colour map of layer index 9 (layer 10 in Bazecor) and
animates the palette underneath it. Write the map once:

```sh
python3 tools/rain_setup.py /dev/cu.usbmodemXXXX
```

Entry `1 + channel*5 + row`, three channels, five rows. The timing lives in
`src/RainChannels.h` and has a desktop check:

```sh
c++ -std=c++17 -o /tmp/rain_check tools/rain_check.cpp && /tmp/rain_check
```

## Macro recorder notes

It records the changes of the keyboard HID report that was sent, not key events. Key
events do not work for this: the superkeys timeline consumes ordinary key presses and
re-injects them later, and modifiers attached to a key (`LSHIFT(Key_9)`) are only added
inside `sendReport()`. Reading the sent report gets all of that for free. Mouse, media
keys and layer changes are not recorded.

Two things that follow for any plugin here: keys of your own must be handled ahead of
`keyRoleManager` in the plugin list (see `Turbo` and `MacroRecorder` in `mainDefy.cpp`),
and `0xD464` / `0xD465` are simply the first codes after `ranges::SAFE_START`, so they
move if new ranges are added.

## The one rule I learned the hard way

Effects computed on the Neuron may only animate the **palette** (`PALETTE_COLORS` plus
`MODE_LED`). My first rain and a single colour stalker sent a colour index map per frame
(`LAYER_KEYMAP_COLORS` / `LAYER_UNDERGLOW_COLORS`). That made the sides drop off the
link about once per 400 packets, with lost and repeated key presses. Details and numbers:
https://github.com/Dygmalab/DefyCommunications/issues/52

`src/SideCanvas.{h,cpp}` is the small helper for the palette-only way.

## Build notes

- Use **gcc-arm-none-eabi 10.3** as the README says. A build with gcc 15.3 did not boot
  on my Neuron; I had to go through the bootloader to get back.
- On macOS the source lists come out in a different order than on Linux, so the linker
  places functions differently. `build/Makefile` here wraps its wildcards in `$(sort ...)`.
  `libraries/Arduino/build/MakeArduinoNRF52833.mk` needs the same; I did not fork that
  repo, this does it:

  ```sh
  python3 - <<'PY'
  import re
  f = 'libraries/Arduino/build/MakeArduinoNRF52833.mk'
  s = open(f).read()
  open(f, 'w').write(re.sub(r'(?<!sort )\$\(wildcard (.*)\)[ \t]*$', r'$(sort $(wildcard \1))', s, flags=re.M))
  PY
  ```

  With that, the unmodified `Defy_v2.6.0` sources built on macOS give a
  `NeuronWireless_defy_final.hex` that is byte-identical to the released
  `Wireless_neuron.hex`.
- The build generates its rule list once (`build/release/obj/.dep`). Delete it after
  adding or removing a source file.

## Not tested

Bluetooth, longer runs over the radio link, battery drain of the rain, turbo together
with superkeys, recording while turbo is on.
