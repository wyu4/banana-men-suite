#include "CommandBuilders.h"
#include "Sensor.h"
#include "Constants.h"
#include "Logger.h"

using namespace Sensor;
using namespace Constants;



static SequentialCommandGroup* periodic_cmd = new SequentialCommandGroup("IMU/periodicCmd", {
    new InstantCommand([]() {
      IMU::periodic();
    }),
    new WaitCommand(IMUConstants::INTERVAL_MS)
  }, true);

static SequentialCommandGroup* log_test_cmd = new SequentialCommandGroup("IMU/logTestCmd", {
    new InstantCommand([]() {
      const auto yaw = IMU::get_yaw_rad();
      Logger.printf("Gyro (yaw): [%.2f]\n", yaw * 180.0 / PI);
    }),
    new WaitCommand(250)
  }, true);

SequentialCommandGroup* IMUBuilder::build_periodic() {
  return periodic_cmd;
}

SequentialCommandGroup* IMUBuilder::build_log_test() {
  return log_test_cmd;
}