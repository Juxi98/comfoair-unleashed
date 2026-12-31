# ComfoAir Unleashed 1.1.0

This version is mostly about units with a CC-Ease. The ComfoAir 200 is now on the list of tested units, thanks to [thk29](https://github.com/thk29), who tested it with a CC-Ease, found several bugs and fixed some of them.

**Update:** if your YAML has `ref: v1.0.0`, write `ref: v1.1.0` and install it again. No option was renamed or removed.

## New

- `panel_display_raw`: the display of a CC-Ease as HEX text, if you want to draw the panel on a dashboard. By thk29.
- `sync_panel_clock`: a button that sets the clock of a CC-Ease, if the panel is connected through the ESP (`proxy_uart`). By thk29.
- The recorder loses less: it keeps the last 64 changes while Home Assistant is away, and numbers the lines in the log.

## Fixed

- Messages were lost when the unit or the panel sent an acknowledge in the middle of them. This happened with a CC-Ease.
- With `proxy_uart`, that acknowledge did not reach the other side, and the ESP hardly got to ask for its own values.
- Asking for the boost twice could switch it off again, but only after the ESP had been running for more than 24 days.
- `panel_display` shows °C and °F correctly, and "level 3 t" while a time delay runs.
- The recorder shows the right weekday when the clock of a CC-Ease is set or read. It was one day late.

Everything in detail is in the [changelog](https://github.com/Juxi98/comfoair-unleashed/blob/main/CHANGELOG.md).

## Tested

- **ComfoAir 160** (firmware v1.40) with a ComfoSense 67 and an ESP32 on the RS232 port: the new code runs there and shows the same values as before. The single functions were tested with [version 1.0.0](https://github.com/Juxi98/comfoair-unleashed/releases/tag/v1.0.0) and not all again.
- **ComfoAir 200** with a CC-Ease, connected through an ESP32-S3 (`proxy_uart`), tested by thk29: one night without a dropout, all values, the boost from Home Assistant, and + and - on the panel. That was `main` shortly before this version. The two new options were tested there afterwards.

Not tested on hardware: every other model, all accessories, most keys of a CC-Ease when the ESP presses them, `tap_uart`, and the resets of the filter hours, of the faults and of all settings.

Please read [controls](https://github.com/Juxi98/comfoair-unleashed/blob/main/doc/controls.md) before you use the boost or a single fan, above all in a house with a stove or open fireplace.

**Do you have another model? [Please tell us what works](https://github.com/Juxi98/comfoair-unleashed/issues/new?template=unit.yml).**

Built on [wichers/esphome-comfoair](https://github.com/wichers/esphome-comfoair) by [wichers](https://github.com/wichers) and the contributors there.
