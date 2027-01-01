#pragma once

// Tests of the radio commands sent over the cable (radio.h), and of the requests left out
// because a panel has just asked for the same. Included by protocol_test.h.

#include "key_test.h"

// Lets the tests turn back the times.
class TestRadio : public esphome::comfoair::RadioCommands
{
public:
  using RadioCommands::unit_asked_at_;
  using RadioCommands::wishes_;
};

struct RadioRig : KeyRig
{
  static const uint8_t UNIT = 0x55; // made up
  esphome::comfoair::ComfoAirSettingNumber speed;
  esphome::comfoair::ComfoAirActionButton short_timer, long_timer, stop;

  explicit RadioRig(bool entities = true) : KeyRig(entities)
  {
    component.set_rf_fan_speed(&speed);
    component.set_rf_timer_short(&short_timer);
    component.set_rf_timer_long(&long_timer);
    component.set_rf_timer_stop(&stop);
    component.started_at_ -= 2000;
  }

  static std::vector<uint8_t> telegram(uint8_t command, std::vector<uint8_t> values)
  {
    std::vector<uint8_t> data = {1, UNIT, 3, 0x21, 0xFA, command, uint8_t(values.size())};
    data.insert(data.end(), values.begin(), values.end());
    data.resize(16);
    return expected_frame(CMD_GET_RF_COMMAND, data);
  }
  static std::vector<uint8_t> ask_unit() { return expected_frame(CMD_GET_RF_STATUS, {}); }
  void unit() { decode(RES_GET_RF_STATUS, {1, 2, 3, 4, UNIT, 0, 0}); }
  // The answer names the speed before the change. Behind it is the address of the network.
  void answer(uint8_t remote = 0x21)
  {
    decode(CMD_SEND_RF_COMMAND, {3, remote, 1, UNIT, 0xFA, 7, 4, 3, 15, 0, 2, 0, 0, 0, 0, 0, 1, 2, 3, 4, 0});
  }
  void sensor_data(uint8_t percent)
  {
    std::vector<uint8_t> data(17, 0);
    data.insert(data.end(), 3, percent);
    decode(RES_GET_SENSOR_DATA, data);
  }
  void wait(uint32_t ms)
  {
    elapse(ms);
    for (auto &wish : component.radio_.*(&TestRadio::wishes_))
    {
      wish.since -= ms;
      wish.sent_at -= ms;
    }
    component.radio_.*(&TestRadio::unit_asked_at_) -= ms;
  }
};

inline void run_radio_command_tests()
{
  using namespace esphome;
  {
    // The wire bytes, written out once.
    CHECK(RadioRig::telegram(1, {30}) == std::vector<uint8_t>({7, 0xF0, 0, 0x39, 16, 1, 0x55, 3, 0x21, 0xFA, 1,   1, 30,
                                                               0, 0,    0, 0,    0,  0, 0,    0, 0x8A, 7,    0x0F}));
  }
  {
    // First the number of the unit, then the command. Nothing is sent without one.
    RadioRig rig(false);
    CHECK(rig.sent().empty());
    CHECK(rig.component.set_rf_fan_speed(30.0f));
    CHECK(rig.sent() == RadioRig::ask_unit());
    CHECK(rig.sent().empty());
    rig.unit();
    CHECK(rig.sent() == RadioRig::telegram(1, {30}));
    CHECK(rig.sent().empty());
    // The answer to another remote, and the number before the unit has answered, prove nothing.
    rig.answer(0x22);
    rig.sensor_data(0);
    CHECK(rig.component.radio_.busy() && !rig.speed.has_state());
    rig.answer();
    CHECK(!rig.component.radio_.busy() && rig.sent().empty());
    rig.sensor_data(15); // Asked for before the answer.
    CHECK(!rig.speed.has_state());
    rig.status_polls = 0;
    rig.wait(2000);
    CHECK(rig.sent() == expected_frame(CMD_GET_SENSOR_DATA, {}) && rig.status_polls == 1);
    rig.sensor_data(30);
    CHECK(rig.speed.state == 30);
    // The number of the unit is known now. 0 turns the speed off.
    rig.speed.make_call().set_value(0).perform();
    CHECK(rig.sent() == RadioRig::telegram(1, {0}));
    // A shorter reply, as in the protocol descriptions, and a value above 100 change nothing.
    rig.answer();
    rig.wait(2000);
    rig.sent();
    rig.decode(RES_GET_SENSOR_DATA, std::vector<uint8_t>(17, 0));
    rig.sensor_data(101);
    CHECK(rig.speed.state == 30);
    rig.sensor_data(0);
    CHECK(rig.speed.state == 0);
  }
  {
    // 0 and 15 to 100 only. The number goes back to what the unit has.
    RadioRig rig(false);
    rig.unit();
    rig.sensor_data(40);
    for (float value : {1.0f, 14.0f, 101.0f, -1.0f, 20.5f, NAN})
      CHECK(!rig.component.set_rf_fan_speed(value));
    int published = 0;
    rig.speed.add_on_state_callback([&](float) { published++; });
    rig.component.set_setting_number_(comfoair::SETTING_RF_FAN_SPEED, 11);
    CHECK(published == 1 && rig.speed.state == 40 && rig.sent().empty() && !rig.component.radio_.busy());
    for (float value : {15.0f, 100.0f})
    {
      CHECK(rig.component.set_rf_fan_speed(value));
      CHECK(rig.sent() == RadioRig::telegram(1, {uint8_t(value)}));
      rig.answer();
    }
  }
  {
    // The timers. A new wish replaces the old one, a speed and a timer go out one after the other.
    RadioRig rig(false);
    rig.unit();
    rig.short_timer.press();
    CHECK(rig.sent() == RadioRig::telegram(3, {3, 10}));
    rig.answer();
    rig.stop.press();
    rig.long_timer.press();
    rig.component.set_rf_fan_speed(20.0f);
    CHECK(rig.sent() == RadioRig::telegram(1, {20}));
    CHECK(rig.sent().empty());
    rig.answer();
    CHECK(rig.sent() == RadioRig::telegram(3, {3, 30}));
    rig.answer();
    rig.stop.press();
    CHECK(rig.sent() == RadioRig::telegram(3, {3, 0}));
    rig.answer();
    CHECK(!rig.component.radio_.busy());
  }
  {
    // Lost: three times at most.
    RadioRig rig(false);
    rig.unit();
    rig.stop.press();
    for (int i = 0; i < 3; i++)
    {
      CHECK(rig.sent() == RadioRig::telegram(3, {3, 0}));
      rig.wait(900);
      CHECK(rig.sent().empty());
      rig.wait(200);
    }
    CHECK(rig.sent().empty() && !rig.component.radio_.busy());
  }
  {
    // A unit that does not tell its number gets no telegram.
    RadioRig rig(false);
    rig.short_timer.press();
    for (int i = 0; i < 9; i++)
    {
      CHECK(rig.sent() == RadioRig::ask_unit());
      rig.wait(1100);
    }
    rig.sent();
    rig.wait(1100);
    CHECK(rig.sent().empty() && !rig.component.radio_.busy());
  }
}

inline void run_radio_boost_tests()
{
  using namespace esphome;
  // A boost that a radio timer runs, short or long, ends by its own command, without a key.
  for (uint8_t timer : {0x20, 0x40})
  {
    RadioRig rig;
    rig.start();
    rig.unit();
    rig.level(4);
    rig.show_boost();
    rig.boost_off(timer);
    rig.show_boost();
    rig.level(4);
    CHECK(rig.sent() == RadioRig::telegram(3, {3, 0}));
    rig.show_boost();
    CHECK(rig.sent().empty());
    rig.answer();
    rig.show_boost();
    CHECK(rig.sent().empty() && rig.component.boost_goal_.active);
    rig.wait(1600);
    CHECK(rig.sent() == expected_frame(CMD_GET_SENSOR_DATA, {}));
    rig.status();
    rig.level(2);
    rig.show(0x5B);
    CHECK(rig.sent().empty() && !rig.component.boost_goal_.active && !rig.boost.state);
  }
  {
    // A status from before the wish does not count: the timer could have ended since.
    RadioRig rig;
    rig.start();
    rig.unit();
    rig.status(0x40);
    rig.show_boost();
    rig.boost.turn_off();
    rig.asked();
    rig.show_boost();
    rig.level(2);
    CHECK(rig.sent().empty());
    rig.status();
    CHECK(rig.sent() == expected_frame(CMD_SET_LEVEL, {2}));
  }
}

// Behind the proxy, and on a line shared with a panel, what the panel asks for is not asked again.
inline void run_heard_poll_tests()
{
  using namespace esphome;
  const auto temperatures = expected_frame(RES_GET_TEMPERATURES, {84, 84, 92, 74, 88, 15, 0, 0, 0});
  const auto poll = expected_frame(CMD_GET_TEMPERATURES, {});
  for (bool proxy : {true, false})
  {
    TestUART unit, display;
    TestComfoAir component;
    sensor::Sensor outside;
    component.set_uart_parent(&unit);
    if (proxy)
      component.set_proxy_uart_component(&display);
    component.set_outside_air_temperature(&outside);
    auto receive = [&](TestUART &from, const std::vector<uint8_t> &bytes)
    {
      from.input.assign(bytes.begin(), bytes.end());
      component.loop();
    };
    auto free_line = [&]
    {
      component.panel_reply_at_ = 0;
      component.bus_owner_ = TestComfoAir::BusOwner::IDLE;
      component.expected_reply_ = 0;
      component.last_display_frame_ = 0;
    };
    // One round over all values, as if the panel were silent meanwhile.
    auto round = [&]
    {
      int polls = 0;
      component.update_counter_ = 0;
      do
      {
        free_line();
        unit.output.clear();
        component.update();
        if (std::search(unit.output.begin(), unit.output.end(), poll.begin(), poll.end()) != unit.output.end())
        {
          polls++;
          receive(unit, temperatures);
        }
      } while (component.update_counter_ != 0);
      return polls;
    };
    CHECK(round() == 1 && component.heard_ == 0); // The ESP's own replies do not count.
    free_line();
    if (proxy)
      receive(display, poll);
    receive(unit, temperatures);
    CHECK(component.heard_ != 0);
    CHECK(round() == 0 && component.heard_ == 0); // Left out once.
    CHECK(round() == 1);
    // A reply that is not valid does not count.
    free_line();
    if (proxy)
      receive(display, poll);
    receive(unit, expected_frame(RES_GET_TEMPERATURES, {84}));
    CHECK(component.heard_ == 0);
  }
}

inline void run_radio_tests()
{
  run_radio_command_tests();
  run_radio_boost_tests();
  run_heard_poll_tests();
}
