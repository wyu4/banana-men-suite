#include "Sensor.h"
#include "Constants.h"
#include "Logger.h"

using namespace Sensor;
using namespace Constants;

float Battery::read_voltage() {
  auto mv = analogReadMilliVolts(PinConstants::BATTERY_INPUT);
  // Logger.printf("Voltage: %umV\n", mv);
  return mv / 1000.0f * BatteryConstants::DIVIDING_FACTOR;
}