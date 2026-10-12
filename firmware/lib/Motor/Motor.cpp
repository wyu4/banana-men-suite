#include "Motor.h"
#include "Constants.h"

using namespace Constants;

struct Motor::Controller
{
  Controller init(uint8_t pin, uint8_t channel, uint32_t frequency_hz, uint8_t resolution_bits)
  {
    ledcSetup(channel, frequency_hz, resolution_bits);
    ledcAttachPin(pin, channel);
  }

  Controller init(uint8_t pin, uint8_t channel)
  {
    return this->init(pin, channel, MotorConstants::DEFAULT_FREQUENCY, MotorConstants::DEFAULT_RESOLUTION);
  }
};