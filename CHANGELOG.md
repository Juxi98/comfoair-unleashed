# Changelog

ComfoAir Unleashed is based on [wichers/esphome-comfoair](https://github.com/wichers/esphome-comfoair) and counts its versions
on its own, starting at 1.0.0. What changed in the original up to its version 1.1.0 is in
[its own changelog](https://github.com/wichers/esphome-comfoair/blob/v1.1.0/CHANGELOG.md).

## [Unleashed 1.2.0]

January 2027. Commands of a Zehnder remote control, without a remote control and without a radio.

### Added

- **Experimental:** [radio commands](doc/controls.md#radio-commands), sent over the cable the way a wall panel passes
  them on. `rf_fan_speed` runs both fans at one speed in %, `rf_timer_short` and `rf_timer_long` start the two times of a remote
  control (P25, P26), and `rf_timer_stop` ends them. For lambdas: `set_rf_fan_speed()`, `start_rf_timer()` and
  `stop_rf_timer()`. The idea comes from [eelcohn/ZehnderComfoair](https://github.com/eelcohn/ZehnderComfoair).
- `rf_input`, `rf_input_supply_demand` and `rf_input_exhaust_demand`: the radio value stored in the unit and the speeds it
  asks for. They are in three bytes of the reply `98` that no description names. The recorder shows them as well.
- `glitch_filter` for the ESP32-S3: the UARTs [ignore pulses shorter than 8 µs](doc/recording.md#short-pulses-on-the-line). Off unless
  set. By thk29, who had 172 damaged messages in two hours without it and 13 with it.

### Changed

- Next to a wall panel, on the same line or behind `proxy_uart`, the ESP no longer asks for a value that the panel has
  asked for since the last round. It reads the reply to the panel instead. Checks after a change are asked for as before.
  The idea comes from ChristianGue in [issue 113](https://github.com/wichers/esphome-comfoair/issues/113) of the original.
- The protocol description has what the ComfoAir 160 does with radio telegrams.

### Fixed

- Switching `boost_ventilation` off now also ends a time that a remote control has started. Before, the ESP pressed the
  fan key, which does not end it.

## [Unleashed 1.1.0]

January 2027. Mostly for units with a CC-Ease. thk29 tested it on a ComfoAir 200.

### Added

- `panel_display_raw`: the 10 bytes of the display of a CC-Ease as HEX text, for a dashboard that draws the panel.
- `sync_panel_clock`: a button that sets the clock of a CC-Ease behind `proxy_uart` to the time of the ESP, and
  `write_panel_clock()` for lambdas.
- [Recorder](doc/recording.md#record-in-home-assistant): `start_recording()` for lambdas, so that a recording with
  `changed_frame` has the values at the start, too.

### Changed

- `changed_frame` keeps the last 64 changes while Home Assistant is not connected, and sends them afterwards. If there
  are more, the oldest ones are left out, not the newest ones.
- The lines of `frame_log` are numbered: a missing number shows that a line was lost.
- `read_all_data` no longer starts again while it is still reading.
- `panel_display` writes "level 3 t" instead of "level 3, shows  t" while a time delay runs.

### Fixed

- The receiver drops an acknowledge (`07 F3`) that a unit or wall panel sends in the middle of a frame it is still
  receiving, and reads the frame to its end instead of discarding it. This also works between the `07` and the `0F` of
  the end and right behind the command, where the acknowledge looks like a part of the frame, and in the recorder.
  Found by thk29 in [wichers/esphome-comfoair#113](https://github.com/wichers/esphome-comfoair/issues/113), with
  captures of a CC-Ease.
- With `proxy_uart`, an acknowledge from inside a frame now reaches the other side as well. Before, it was taken
  out and dropped, so the sender of the last frame did not learn that it had arrived. By thk29.
- `panel_display` tells °C from °F and no longer adds "X1, X3", which are parts of the letter C. Found by ChristianGue
  and thk29 in the same issue.
- With `proxy_uart`, a poll that finds the bus busy now goes out in the next gap. Before, it was left out until the
  next one, and with a panel that asks all the time hardly any poll got through. By thk29.
- The recorder and `panel_clock` name the right weekday in the clock messages `35` and `38`. It was one day late.
- Asking for the boost a second time could press the key a second time, if the ESP had been running for more than 24.8 days
  and had not sent a level since the start, and in a few seconds every 49.7 days. Found by thk29 and bruvv.

## [Unleashed 1.0.0]

December 2026. The first version, compared here with version 1.1.0 of the original and its
[pull request 112](https://github.com/wichers/esphome-comfoair/pull/112). What was tested on a unit is in the
[list of all values and settings](doc/entities.md).

### Added

- Four levels that you load with a few lines, [easy, advanced, installer and developer](README.md#3-choose-a-level).
  Each contains the one before. They need ESPHome 2026.9.0 or newer; a YAML with all lines of your own works as well.
- [Climate entity](doc/controls.md): Absent as a fan mode with a name of your own (`climate_absent_fan_mode`), Off
  (`climate_off_mode`), without Auto (`climate_auto_fan_mode: false`), and the choice of the fans as presets
  (`climate_fan_presets`).
- What the keys of a CC-Ease do, without a CC-Ease: `boost_ventilation`, `balance_select` for a single fan,
  `init_mode`, [buttons for the keys](doc/controls.md#keys-init-and-panel-lock), and `rs232_mode_select`, which can lock
  the wall panel. What its display shows is there, too, for example `running_level` and `time_delay_active`.
- [The settings of a ComfoSense](doc/comfosense.md): time delays, comfort temperature, frost protection level,
  installed parts, unit type, priority, the last three faults, self-test, and the reset of all settings with a password.
- The [accessories](doc/accessories.md): analog inputs, radio input, ground heat exchanger, post-heating, kitchen hood,
  enthalpy exchanger and cooling unit. **Not tested on a unit that has them.**
- `heat_recovery_efficiency`, `supply_air_efficiency` and `filter_weeks_remaining`, the state of the switch inputs, the
  versions of the parts, `error_active`, and one `..._sensor_present` for each temperature sensor.
- Values heard from a wall panel or a radio remote control, or sent to a Combiflow, for example
  `panel_room_temperature`.
- A [recorder](doc/recording.md) for the serial line: `frame_log`, `frame_catalogue`, `read_all_data`, `changed_frame`,
  `panel_display` and `tap_uart`.
- `component_version`, which comes from version 1.2.1 of the original, and `options:` for
  [names of your own](doc/controls.md#names-of-your-own-for-selects) in the selects.
- Methods for lambdas, among them `set_fan_level()`, `set_time_delay()`, `press_key()` and `set_rs232_mode()`.
- Pages about the [protocol](doc/protocol.md) with sources, about [open points](doc/open-points.md), and
  [questions and answers](doc/questions.md).

### Changed

- **Beside a wall panel** the ESP sends only in the pause after a reply to the panel, one message per pause. It checks
  a level and the fan percentages with the next replies and sends them again up to three times. On a ComfoAir 160 with a
  ComfoSense a change took up to 13 seconds before and sometimes got lost; now it takes about 2.
- As soon as the unit reports a new fan percentage, the ESP also asks for the rpm every 2 seconds for a
  minute. The other values come as before.
- The temperatures T1 to T4 send the mean of a minute once a minute (`throttle_average: 60s`). `filters:` replaces it.
- The climate entity shows the supply air (T2). `climate_temperature_source: return_air` brings the return air back.
  It shows tenths of a degree now, not only half degrees.
- Fan percentages accept the range of the installer menu: absent 0 or 15 to 97, low 16 to 98, medium 17 to 99, high
  18 to 100. Each level must be above the one below. A refused change goes back to the value of the unit.
- T1 to T4 are only set by the reply 0xD2, no longer by 0x10, which does not tell which sensors are there.
- Damaged replies are in the log at debug level, no longer as warnings.

### Removed

- The example files of the original. The four levels replace them. The Wi-Fi, the hotspot and the keys come from the
  ESPHome Device Builder; for a web page add `web_server:`.
- The C++ classes `ComfoAirNumber`, `ComfoAirSyncButton`, `ComfoAirFilterResetButton` and
  `ComfoAirErrorResetButton`. This only concerns a lambda that names one of them.

### Fixed

- `frost_protection_level` was off by one: the unit counts 1 to 4 for P52 0 to 3. Nominal protection showed
  "Economy", and economy "Unknown". Adapt automations that compare this text.
- Two changes of the fan percentages shortly after one another keep both.
- The versions of the unit were asked for only once after the start. If that reply got lost, they stayed unknown.
- The status was asked for only once, too: what is installed, the unit size and `p10_active` to `p97_active` followed the
  unit only while a wall panel asked for them. Now it is part of every round.
- A temperature the unit no longer reports becomes unknown. It kept its last value before.
- A bypass position of 0xFF means unknown. `bypass_valve` showed 255 % and `bypass_valve_open` ON.
- `filter_status` shows "H2O" for the value 2, not "Unknown".
- `intake_fan_speed_rpm` and `exhaust_fan_speed_rpm` ignored `accuracy_decimals`.
- After 49.7 days without an answer `connected` turned on again for a while and `response_age` began at 0 again.
- With `proxy_uart`, the messages 0x33, 0x35 and 0x39 of the panel kept the line reserved until a timeout.
