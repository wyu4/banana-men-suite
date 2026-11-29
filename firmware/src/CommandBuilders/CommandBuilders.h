#pragma once
#include "Commands.h"

using namespace Commands;

namespace StatusLightBuilder {
  Command* build_disabled();
  Command* build_enabled();
}

namespace ChassisBuilder {
  Command* build_disabled();
  Command* build_periodic();
  Command* build_idle();
  Command* build_teleop();
  Command* build_auto();
}