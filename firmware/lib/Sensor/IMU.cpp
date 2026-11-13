#include "Sensor.h"
#include "Constants.h"
#include "AdafruitSensors.h"
#include "Logger.h"

using namespace Constants;
using Sensor::IMU;

static Adafruit_MPU6050 sensor;
static sensors_event_t acceleration, gyro, temperature;

void IMU::init() {
  if (!sensor.begin(IMUConstants::I2C_ADDRESS)) {
    Logger.printf("I2C failed to find the IMU at address %u.\n", IMUConstants::I2C_ADDRESS);
    return;
  }
  sensor.setAccelerometerRange(IMUConstants::ACCEL_RANGE);
  sensor.setGyroRange(IMUConstants::GYRO_RANGE);
  sensor.setFilterBandwidth(IMUConstants::FILTER_BANDWIDTH);
  Logger.printf("Initialized IMU at address %u.\n", IMUConstants::I2C_ADDRESS);
  delay(100);
}

void IMU::periodic() {
  sensor.getEvent(&acceleration, &gyro, &temperature);
}

sensors_vec_t IMU::get_acceleration() {
  return acceleration.acceleration;
}

sensors_vec_t IMU::get_gyro() {
  return gyro.gyro;
}

float IMU::get_temperature_c() {
  return temperature.temperature;
}