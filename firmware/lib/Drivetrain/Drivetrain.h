#pragma once

#include "Motor.h"

namespace Drivetrain
{
  struct DifferentialDrive
  {
    DifferentialDrive(Motor::Controller leftController, Motor::Controller rightController);
  };
}