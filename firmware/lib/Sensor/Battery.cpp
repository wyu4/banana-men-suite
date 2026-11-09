#include "Sensor.h"
#include "Constants.h"

using namespace Sensor;
using namespace Constants;

float Battery::read_voltage() {
  return analogRead(PinConstants::BATTERY_INPUT) * BatteryConstants::ADC_TO_BATTERY;
}