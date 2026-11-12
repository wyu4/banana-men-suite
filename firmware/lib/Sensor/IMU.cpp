#include "Sensor.h"
#include "Constants.h"
#include <Adafruit_MPU6050.h>

using namespace Constants;

#define IMU Sensor::IMU

static Adafruit_MPU6050 sensor = Adafruit_MPU6050();

void IMU::init() {
  sensor.begin(IMUConstants::I2C_ADDRESS);
}