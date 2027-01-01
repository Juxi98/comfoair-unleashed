#pragma once

// New in ComfoAir Unleashed (GPL-3.0).
//
// Commands of a Zehnder radio remote control, sent over the cable. A wall panel passes
// the telegrams it receives on to the unit (0x39), and the unit answers with one for the
// sender (0x40). The ESP does the same as if it had received them, so no radio is needed.
//
// The idea comes from the research plan of https://github.com/eelcohn/ZehnderComfoair.
// Tested on a ComfoAir 160 with a ComfoSense 67, see doc/protocol.md.

#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "registers.h"

#include <cstdint>
#include <cstring>

namespace esphome
{
namespace comfoair
{

class RadioCommands
{
public:
  static const uint8_t FAN_SPEED_MIN = 15; // the unit ignored a lower one, except 0
  static const uint8_t FAN_SPEED_MAX = 100;
  // The unit only looks whether the time is the short or the long one, or 0. It takes the
  // minutes from its own settings P25 and P26.
  static const uint8_t TIMER_OFF = 0;
  static const uint8_t TIMER_SHORT = 10;
  static const uint8_t TIMER_LONG = 30;

  void set_fan_speed(uint8_t percent) { this->want_(FAN_SPEED, percent); }
  void set_timer(uint8_t minutes) { this->want_(TIMER, minutes); }

  // A command waits, or the unit has not answered it yet.
  bool busy() const { return this->wishes_[FAN_SPEED].active || this->wishes_[TIMER].active; }
  bool fan_speed_waits() const { return this->wishes_[FAN_SPEED].active; }

  // The number of the unit in its radio network, from 0xE6. Telegrams go to that number.
  void set_unit(uint8_t id)
  {
    this->unit_ = id;
    this->unit_known_ = true;
  }

  // Ask the unit for its number now?
  bool needs_unit()
  {
    if (!this->busy() || this->unit_known_ || millis() - this->unit_asked_at_ < ANSWER_MS)
      return false;
    this->unit_asked_at_ = millis();
    return true;
  }

  // Give up what takes too long.
  void expire()
  {
    for (Wish &wish : this->wishes_)
    {
      if (!wish.active)
        continue;
      const bool unanswered = wish.attempts == ATTEMPTS && millis() - wish.sent_at >= ANSWER_MS;
      if (!unanswered && millis() - wish.since < EXPIRE_MS)
        continue;
      ESP_LOGW(LOG_TAG, "Radio command not done: %s",
               !this->unit_known_ ? "the unit does not tell its number in the radio network"
                                  : (wish.attempts == 0 ? "the line was not free" : "the unit does not answer it"));
      wish.active = false;
    }
  }

  // The next telegram to send, false if there is none now. One at a time: the answers look alike.
  bool next(uint8_t (&telegram)[CMD_GET_RF_COMMAND_LENGTH])
  {
    if (!this->unit_known_)
      return false;
    for (uint8_t i = 0; i < WISHES; i++)
    {
      const Wish &wish = this->wishes_[i];
      if (!wish.active)
        continue;
      if (wish.attempts == ATTEMPTS || (wish.attempts != 0 && millis() - wish.sent_at < ANSWER_MS))
        return false;
      memset(telegram, 0, sizeof(telegram));
      telegram[0] = TYPE_UNIT;
      telegram[1] = this->unit_;
      telegram[2] = TYPE_REMOTE;
      telegram[3] = REMOTE_ID;
      telegram[4] = LIFETIME;
      telegram[5] = i == FAN_SPEED ? 0x01 : 0x03;
      telegram[6] = i == FAN_SPEED ? 1 : 2;
      // The unit does not look at the level of a timer, it always runs at High.
      telegram[7] = i == FAN_SPEED ? wish.value : 3;
      telegram[8] = i == FAN_SPEED ? 0 : wish.value;
      this->next_ = i;
      return true;
    }
    return false;
  }

  // The telegram of next() is out.
  void sent()
  {
    Wish &wish = this->wishes_[this->next_];
    wish.attempts++;
    wish.sent_at = millis();
    this->sent_ = this->next_;
  }

  // A message 0x40. True if it answers the telegram sent last.
  bool answered(const uint8_t *data, uint8_t length)
  {
    if (this->sent_ == WISHES || length < 16 || data[0] != TYPE_REMOTE || data[1] != REMOTE_ID || data[5] != 0x07)
      return false;
    this->wishes_[this->sent_].active = false;
    this->sent_ = WISHES;
    return true;
  }

protected:
  static constexpr const char *LOG_TAG = "comfoair";
  enum : uint8_t
  {
    FAN_SPEED = 0,
    TIMER = 1,
    WISHES = 2,
  };
  static const uint8_t TYPE_UNIT = 0x01;
  static const uint8_t TYPE_REMOTE = 0x03;
  static const uint8_t REMOTE_ID = 0x21; // any number, the unit also takes one that is not linked
  static const uint8_t LIFETIME = 0xFA;
  static const uint8_t ATTEMPTS = 3;
  static const uint32_t ANSWER_MS = 1000; // the tested unit took 0.3 s
  static const uint32_t EXPIRE_MS = 10000;

  struct Wish
  {
    bool active{false};
    uint8_t value{0};
    uint8_t attempts{0};
    uint32_t since{0};
    uint32_t sent_at{0};
  };

  void want_(uint8_t index, uint8_t value)
  {
    Wish &wish = this->wishes_[index];
    // An answer on its way belongs to the old value.
    if (this->sent_ == index)
      this->sent_ = WISHES;
    wish = Wish{};
    wish.active = true;
    wish.value = value;
    wish.since = millis();
    this->unit_asked_at_ = wish.since - ANSWER_MS;
  }

  Wish wishes_[WISHES]{};
  uint8_t next_{0};
  uint8_t sent_{WISHES}; // not answered yet, WISHES = none
  bool unit_known_{false};
  uint8_t unit_{0};
  uint32_t unit_asked_at_{0};
};

} // namespace comfoair
} // namespace esphome
