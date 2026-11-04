#include "Commands.h"
#include "Logger.h"
#include <atomic>

using namespace Commands;

#define Phase RobotPhase::Phase

static std::atomic<Phase> current_phase{ Phase::IDLE };
static std::atomic<bool> current_enabled{ false };

const char* phase_to_string(Phase c) {
  switch (c) {
  case Phase::IDLE: return "idle";
  case Phase::AUTO: return "auto";
  case Phase::TELEOP: return "teleop";
  default: return "unknown";
  }
}

Phase RobotPhase::get_robot_phase() {
  return current_phase.load();
}

bool RobotPhase::get_robot_enabled() {
  return current_enabled.load();
}

void RobotPhase::set_robot_phase(Phase new_phase) {
  // Logger.printf("Phase set to [%s]\n", phase_to_string(new_phase));
  current_phase = new_phase;
}

void RobotPhase::set_robot_enabled(bool new_enabled) {
  // Logger.printf("Enabled set to [%u]\n", new_enabled ? 1 : 0);
  current_enabled = new_enabled;
}