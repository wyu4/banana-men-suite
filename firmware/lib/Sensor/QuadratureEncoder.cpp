#include "Sensor.h"
#include "Constants.h"
#include <Logger.h>

using namespace Constants;
using namespace Sensor;

QuadratureEncoder::QuadratureEncoder(uint8_t pin_a, uint8_t pin_b, bool inverted) : ch_a(pin_a), ch_b(pin_b), inversion_multiplier(inverted ? -1 : 1) {

}

QuadratureEncoder::QuadratureEncoder(uint8_t pin_a, uint8_t pin_b) : QuadratureEncoder(pin_a, pin_b, false) {

}

void QuadratureEncoder::init() {
  pinMode(ch_a, INPUT);
  pinMode(ch_b, INPUT);
  last_a = digitalRead(ch_a) == HIGH;
  last_b = digitalRead(ch_b) == HIGH;
}

void QuadratureEncoder::update() {

  const bool a = digitalRead(ch_a) == HIGH;
  const bool b = digitalRead(ch_b) == HIGH;
  // Logger.printf("A:[%u],B:[%u]\n", a ? 1 : 0, b ? 1 : 0);

  // Check if a or b changed (neither will ever change at the same time)
  if (a != last_a) {
    last_a = a;
    // Increase direction if a updated before b
    counts.fetch_add((a != b ? 1 : -1) * inversion_multiplier);
  }
  else if (b != last_b) {
    last_b = b;
    // Increase direction if b followed a
    counts.fetch_add((a == b ? 1 : -1) * inversion_multiplier);
  }
}

double QuadratureEncoder::read_rotations() {
  return (double)(counts.load()) / (double)MotorConstants::COUNTS_PER_ROT * MotorConstants::MOTOR_REDUCTION;
}

double QuadratureEncoder::read_deg() {
  return read_rotations() * 360.0;
}

double QuadratureEncoder::read_rad() {
  return read_deg() * DEG_TO_RAD;
}