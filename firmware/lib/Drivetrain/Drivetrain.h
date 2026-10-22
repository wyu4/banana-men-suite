#pragma once

#include "Motor.h"

namespace Drivetrain
{
  struct TankDrivetrain
  {
    TankDrivetrain(Motor::Controller leftController, Motor::Controller rightController);
  };
}