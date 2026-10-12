#pragma once
#include <Arduino.h>

namespace Motor
{
  const int FREQUENCY = 50;  // Hz
  const int RESOLUTION = 11; // Bits
  const int PWM_MIN = 1000;  // Minimum pulse width in microseconds
  const int PWM_MAX = 2000;  // Maximum pulse width in microseconds

  struct Controller
  {
    const uint8_t channel;
    Controller(uint8_t pin, uint8_t channel);
  };
}