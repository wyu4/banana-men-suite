#include "Sensor.h"
#include "Constants.h"
#include <Logger.h>
#include <ESP32Encoder.h>

using namespace Constants;
using namespace Sensor;

QuadratureEncoder::QuadratureEncoder(uint8_t pin_a, uint8_t pin_b, bool inverted) : ch_a(pin_a), ch_b(pin_b), inversion_multiplier(inverted ? -1 : 1) {

}

QuadratureEncoder::QuadratureEncoder(uint8_t pin_a, uint8_t pin_b) : QuadratureEncoder(pin_a, pin_b, false) {

}

void QuadratureEncoder::init() {
  ESP32Encoder::useInternalWeakPullResistors = puType::none;
  encoder.attachFullQuad(ch_a, ch_b);
  encoder.clearCount();
  counts = 0;
  last_micros = micros();
  window_start_counts = 0;
}

void QuadratureEncoder::update() {
  const int32_t current = (int32_t)encoder.getCount() * inversion_multiplier;
  counts = current;

  const unsigned long now = micros();
  const unsigned long dt = now - last_micros;
  if (dt >= MotorConstants::VELOCITY_WINDOW_MS * 1000) {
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
  return read_deg_per_sec() * DEG_TO_RAD;
}

double QuadratureEncoder::read_m() {
  return read_rotations() * ChassisConstants::DIST_PER_SPROCKET_REV_M;
}

double QuadratureEncoder::read_m_per_s() {
  return read_rotations_per_sec() * ChassisConstants::DIST_PER_SPROCKET_REV_M;
}