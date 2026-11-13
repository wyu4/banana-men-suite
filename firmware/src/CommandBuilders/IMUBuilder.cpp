#include "CommandBuilders.h"
#include "Sensor.h"
#include "Constants.h"

using namespace Sensor;
using namespace Constants;

static SequentialCommandGroup* periodic_cmd = new SequentialCommandGroup("IMU/periodicCmd", {
    new InstantCommand([]() {
      IMU::periodic();
    }),
    new WaitCommand(IMUConstants::INTERVAL_MS)
  }, true);

SequentialCommandGroup* IMUBuilder::build_periodic() {
  return periodic_cmd;
}