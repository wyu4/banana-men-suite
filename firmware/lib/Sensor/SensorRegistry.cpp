#include "Sensor.h"
#include "DataService.h"
#include "Constants.h"
#include "Logger.h"

using namespace Sensor;
using namespace Constants::ChassisConstants;

static QuadratureEncoder* left_encoder = nullptr;
static QuadratureEncoder* right_encoder = nullptr;
static std::atomic<bool> imu_registered{ false };
static DataService::HeadingFilter* heading_filter = nullptr;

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

void SensorRegistry::initialize_heading_filter() {
  if (heading_filter) {
    free(heading_filter);
  }
  heading_filter = new DataService::HeadingFilter(
    HeadingFilterConstants::R_GYRO,
    HeadingFilterConstants::R_DIFF_BASE,
    HeadingFilterConstants::K_ENC,
    HeadingFilterConstants::Q_BIAS,
    HeadingFilterConstants::V_STOP,
    HeadingFilterConstants::W_EFF
  );
  heading_filter->setup(IMU::get_init_bias(), 1e-8);
  Logger.println("Initialized heading filter.");
}

double SensorRegistry::get_filtered_heading() {
  if (!heading_filter) return 0;
  return heading_filter->get_estimated_heading();
}

double SensorRegistry::get_filtered_heading_rate() {
  if (!heading_filter) return 0;
  return heading_filter->get_estimated_heading_rate();
}

void SensorRegistry::update_filtered_heading() {
  if (!heading_filter);
  heading_filter->update(
    left_encoder->read_rotations_per_sec() * DIST_PER_SPROCKET_REV_M,
    right_encoder->read_rotations_per_sec() * DIST_PER_SPROCKET_REV_M,
    IMU::get_yaw_rad_per_s()
  );
}