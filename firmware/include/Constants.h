#pragma once
#include <Arduino.h>

namespace Constants
{
  namespace MotorConstants
  {
    const uint32_t DEFAULT_FREQUENCY = 50; // Hz
    const uint8_t DEFAULT_RESOLUTION = 11; // Bits
    const int PWM_MIN = 1000;              // Minimum pulse width in microseconds
    const int PWM_MAX = 2000;              // Maximum pulse width in microseconds
  }
}