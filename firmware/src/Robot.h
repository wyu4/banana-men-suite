#pragma once
#include "Commands.h"

using namespace Commands;

namespace Robot {
  void autonomous_init(CommandScheduler* scheduler);

  void autonomous_periodic();

  void teleop_init(CommandScheduler* scheduler);

  void teleop_periodic();

  void idle_init();

  void idle_periodic();
}