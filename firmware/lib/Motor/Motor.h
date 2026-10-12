#pragma once
#include <Arduino.h>

namespace Motor
{
  struct Controller
  {
    const uint8_t channel;
    bool inverted;

    /**
     * Initializes the motor controller with custom frequency (hertz) and resolution (bits)
     */
    Controller init(uint8_t pin, uint8_t channel, uint32_t frequency_hz, uint8_t resolution_bits);

    /**
     * Initializes the motor controller with default frequency (hertz) and resolution (bits)
     */
    Controller init(uint8_t pin, uint8_t channel);
  };
}