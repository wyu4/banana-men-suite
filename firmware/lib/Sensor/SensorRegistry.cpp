#include "Sensor.h"

using namespace Sensor;

static QuadratureEncoder* left_encoder = nullptr;
static QuadratureEncoder* right_encoder = nullptr;
static std::atomic<bool> imu_registered{ false };

QuadratureEncoder* SensorRegistry::get_left_encoder() {
  return left_encoder;
}

QuadratureEncoder* SensorRegistry::get_right_encoder() {
  return right_encoder;
}

void SensorRegistry::register_left_encoder(QuadratureEncoder* enc) {
  left_encoder = enc;
}

void SensorRegistry::register_right_encoder(QuadratureEncoder* enc) {
  right_encoder = enc;
}

bool SensorRegistry::imu_is_registered() {
  return imu_registered.load();
}

void SensorRegistry::register_imu() {
  imu_registered = true;
}