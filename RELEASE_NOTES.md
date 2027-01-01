# ComfoAir Unleashed 1.2.0

Set both fans to any speed in %, and start the two timers of a Zehnder remote control. You need no remote control and no radio for it, the ESP sends the commands over its cable.

**Update:** if your YAML has `ref: v1.1.0`, write `ref: v1.2.0` and install it again. No option was renamed or removed.

## New (experimental)

- `rf_fan_speed`: one speed for both fans, 15 to 100 %, or 0 to go back to the level. The radio input (`rf_input_enabled`, P850) has to be on. The speed of the level still counts if it is higher, so this cannot slow the unit down.
- `rf_timer_short`, `rf_timer_long`: both fans at High for the time in P25 or P26. `rf_timer_stop` ends it, and on the tested unit also the party timer of a ComfoSense.
- `rf_input`: the value the unit has stored.

How they work is in [controls](https://github.com/Juxi98/comfoair-unleashed/blob/main/doc/controls.md#radio-commands). The idea comes from [eelcohn/ZehnderComfoair](https://github.com/eelcohn/ZehnderComfoair).

## Better

- If you have a CC-Ease or ComfoSense on the same line or behind `proxy_uart`, the ESP no longer asks for values the panel has just asked for. That leaves more room on the line. Idea by [ChristianGue](https://github.com/ChristianGue).
- `glitch_filter: true` lets an ESP32-S3 ignore short pulses on the line, which damage messages. Off unless you set it. By [thk29](https://github.com/thk29).
- Switching `boost_ventilation` off now also ends a timer of a remote control.

Everything in detail is in the [changelog](https://github.com/Juxi98/comfoair-unleashed/blob/main/CHANGELOG.md).

## Tested

- **ComfoAir 160** (firmware v1.40) with a ComfoSense 67: `rf_fan_speed`, the three timer buttons and `rf_input` worked, and switching `boost_ventilation` off ended a timer of a remote control.
- **ComfoAir 200** with a CC-Ease, connected through an ESP32-S3: thk29 tested `glitch_filter` there with version 1.1.0. In two hours each, 172 messages were damaged without it and 13 with it.
- **The fewer requests next to a panel** were only tested in software so far.

Not tested on hardware: the radio commands on any other model or without a ComfoSense, all accessories, most keys of a CC-Ease when the ESP presses them, `tap_uart`, and the resets of the filter hours, of the faults and of all settings.

Please read [controls](https://github.com/Juxi98/comfoair-unleashed/blob/main/doc/controls.md) before you use the boost or a single fan, above all in a house with a stove or open fireplace.

**Do you have another model? [Please tell us what works](https://github.com/Juxi98/comfoair-unleashed/issues/new?template=unit.yml).**

Built on [wichers/esphome-comfoair](https://github.com/wichers/esphome-comfoair) by [wichers](https://github.com/wichers) and the contributors there.
