#pragma once
#include "Commands.h"

using namespace Commands;
#define scheduler CommandScheduler::get_default()

namespace Robot {
  void setup();

  void robot_periodic();

  void enable_init();

  void disable_init();

  void autonomous_init();

  void autonomous_periodic();

  void teleop_init();

  void teleop_periodic();

  void idle_init();

  void idle_periodic();
}