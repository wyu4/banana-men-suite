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
  last_micros = micros();
  window_start_counts = counts.load();
}

void QuadratureEncoder::update() {

  const bool a = digitalRead(ch_a) == HIGH;
  const bool b = digitalRead(ch_b) == HIGH;
  const unsigned long now = micros();
  const unsigned long dt = now - last_micros;
  // Logger.printf("A:[%u],B:[%u]\n", a ? 1 : 0, b ? 1 : 0);

  // Check if a or b changed (neither will ever change at the same time)
  if (a != last_a) {
    last_a = a;
    // Increase direction if a updated before b
    counts.fetch_add((a != b ? 1 : -1) * inversion_multiplier);\
  }
  else if (b != last_b) {
    last_b = b;
    // Increase direction if b followed a
    counts.fetch_add((a == b ? 1 : -1) * inversion_multiplier);
  }

  if (dt >= MotorConstants::VELOCITY_WINDOW_MS * 1000000) {
    const int32_t current = counts.load();
    counts_per_sec = (float)(current - window_start_counts) * 1000000.0f / ((float)dt);
    window_start_counts = current;
    last_micros = now;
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

double QuadratureEncoder::read_rotations_per_sec() {
  return (double)(counts_per_sec.load()) / (double)MotorConstants::COUNTS_PER_ROT * MotorConstants::MOTOR_REDUCTION;
}

double QuadratureEncoder::read_deg_per_sec() {
  return read_rotations_per_sec() * 360.0;
}

double QuadratureEncoder::read_rad_per_sec() {
  return read_rotations_per_sec() * DEG_TO_RAD;
}