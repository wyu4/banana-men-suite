#pragma once
#include "Commands.h"

using namespace Commands;

namespace IMUBuilder {
  /**
   * Build the update cycle command for the robot
   */
  SequentialCommandGroup* build_periodic();

  SequentialCommandGroup* build_log_test();

}

namespace MotorBuilder {
  Command* build_idle();
  Command* build_periodic();
  SequentialCommandGroup* build_log_test();
  Command* build_teleop();
  Command* build_push_test();
  InstantCommand* build_disable();
}

// namespace ChassisBuilder {
//   Command* build_teleop();
//   Command* build_idle();
// }

namespace StatusLightBuilder {
  SequentialCommandGroup* build_disabled();
  SequentialCommandGroup* build_enabled();
}