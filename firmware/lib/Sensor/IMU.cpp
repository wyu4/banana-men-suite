#include "Sensor.h"
#include "Constants.h"
#include "AdafruitSensors.h"
#include "Logger.h"

using namespace Constants;
using namespace FuseService;
using Sensor::IMU;

static Adafruit_MPU6050 sensor;
static sensors_event_t a, g, temperature;

static float bias = 0;
static float yaw_rad = 0;
static float yaw_rate_rad_s = 0;
static unsigned long prev_micros = 0;

void IMU::init() {
  if (!Wire.begin(PinConstants::IMU::IMU_SDA, PinConstants::IMU::IMU_SCL)) {
    Logger.println("Could not initiate Wire.h for IMU's I2C.");
    return;
  };
  if (!sensor.begin(IMUConstants::I2C_ADDRESS, &Wire)) {
    Logger.printf("I2C failed to find the IMU at address 0x%x.\n", IMUConstants::I2C_ADDRESS);
    return;
  }
  sensor.setAccelerometerRange(IMUConstants::ACCEL_RANGE);
  sensor.setGyroRange(IMUConstants::GYRO_RANGE);
  sensor.setFilterBandwidth(IMUConstants::FILTER_BANDWIDTH);
  Logger.printf("Initialized IMU at address 0x%x.\n", IMUConstants::I2C_ADDRESS);
  delay(100);

  Logger.printf("Calibrating IMU... Don't touch.\n", IMUConstants::I2C_ADDRESS);
  float sum = 0;
  for (unsigned int i = 0; i < IMUConstants::CALIBRATION_SAMPLE_NUM; i++) {
    sensor.getEvent(&a, &g, &temperature);
    sum += g.gyro.z;
    // Logger.printf("+%frad/s\n", g.gyro.z);
    delay(5);
  }
  bias = sum / (float)IMUConstants::CALIBRATION_SAMPLE_NUM;

  Logger.printf("IMU calibrated, yaw offset of %frad/s.\n", bias);
  prev_micros = micros();
}

void IMU::periodic() {
  sensor.getEvent(&a, &g, &temperature);

  unsigned long now = micros();
  float dt_sec = (now - prev_micros) / 1000000.0;
  prev_micros = now;

  // float increment = (g.gyro.z - offset_yaw) * dt_sec;
  // if (abs(increment)) {
  yaw_rate_rad_s = g.gyro.z;
  yaw_rad += (yaw_rate_rad_s - bias) * dt_sec;
  // }

  if (yaw_rad > PI) yaw_rad -= 2 * PI;
  if (yaw_rad < -PI) yaw_rad += 2 * PI;
}

sensors_vec_t IMU::get_acceleration() {
  return a.acceleration;
}

sensors_vec_t IMU::get_gyro() {
  return g.gyro;
}

float IMU::get_temperature_c() {
  return temperature.temperature;
}

float IMU::get_yaw() {
  return yaw_rad;
}

void IMU::fill_state(IMUState* state) {
  state->bias = bias;
  state->rate = yaw_rate_rad_s;
  state->theta = yaw_rad;
}