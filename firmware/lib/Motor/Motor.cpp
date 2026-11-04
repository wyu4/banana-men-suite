#include "Motor.h"
#include "Constants.h"

using namespace Constants;

struct Motor::Controller
{
  Controller init(uint8_t pin, uint8_t channel)
  {
    ledcSetup(channel, MotorConstants::FREQUENCY, MotorConstants::RESOLUTION);
    ledcAttachPin(pin, channel);
  }
};