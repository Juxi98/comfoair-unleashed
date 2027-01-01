#pragma once

// Part of ComfoAir Unleashed (GPL-3.0).

#include "esphome/core/defines.h"

#ifdef USE_COMFOAIR_GLITCH_FILTER

#include "esphome/components/uart/uart_component_esp_idf.h"
#include "esphome/core/log.h"
#include "hal/misc.h"
#include "hal/uart_ll.h"

namespace esphome
{
namespace comfoair
{

// Let a UART of an ESP32-S3 ignore pulses shorter than 8 us. A bit at 9600 baud lasts 104 us.
// The registers are written here, because ESP-IDF has no function for them before version 6.
inline void enable_glitch_filter(uart::UARTComponent *bus)
{
  static const char *const FILTER_TAG = "comfoair";
  if (bus == nullptr)
    return;
  const uint8_t number = static_cast<uart::IDFUARTComponent *>(bus)->get_hw_serial_number();
  uart_dev_t *hw = UART_LL_GET_HW(number);
  soc_module_clk_t clock;
  uint32_t clock_hz = 0;
  uart_ll_get_sclk(hw, &clock);
  if (uart_get_sclk_freq(static_cast<uart_sclk_t>(clock), &clock_hz) != ESP_OK)
  {
    ESP_LOGW(FILTER_TAG, "Glitch filter of UART %u not set", number);
    return;
  }
  // The filter counts cycles of the divided UART clock, at most 255.
  const uint32_t filter_hz = clock_hz / (HAL_FORCE_READ_U32_REG_FIELD(hw->clk_conf, sclk_div_num) + 1);
  const uint32_t cycles = filter_hz / 125000; // 8 us
  HAL_FORCE_MODIFY_U32_REG_FIELD(hw->rx_filt, glitch_filt, cycles < 255 ? cycles : 255);
  hw->rx_filt.glitch_filt_en = 1;
}

} // namespace comfoair
} // namespace esphome

#endif // USE_COMFOAIR_GLITCH_FILTER
