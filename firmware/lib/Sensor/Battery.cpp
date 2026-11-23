#include "Sensor.h"
#include "Constants.h"

using namespace Sensor;
using namespace Constants;

float Battery::read_voltage() {
  return analogReadMilliVolts(PinConstants::BATTERY_INPUT) / 1000.0f * BatteryConstants::DIVIDING_FACTOR;
}