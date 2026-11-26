#include "Commands.h"
#include <Arduino.h>
#include "Logger.h"
#include <atomic>

using namespace Commands;

#define Phase RobotState::Phase

static std::atomic<Phase> current_phase{ Phase::IDLE };
static std::atomic<bool> current_enabled{ false };
static std::atomic<int8_t> x_state{ 0 };
static std::atomic<int8_t> y_state{ 0 };

const char* phase_to_string(Phase c) {
  switch (c) {
  case Phase::IDLE: return "idle";
  case Phase::AUTO: return "auto";
  case Phase::TELEOP: return "teleop";
  default: return "unknown";
  }
}

Phase RobotState::get_robot_phase() {
  return current_phase.load();
}

bool RobotState::get_robot_enabled() {
  return current_enabled.load();
}

void RobotState::set_robot_phase(Phase new_phase) {
  // Logger.printf("Phase set to [%s]\n", phase_to_string(new_phase));
  current_phase = new_phase;
}

void RobotState::set_robot_enabled(bool new_enabled) {
  // Logger.printf("Enabled set to [%u]\n", new_enabled ? 1 : 0);
  current_enabled = new_enabled;
}

int8_t RobotState::get_robot_x() {
  return constrain(x_state.load(), -1, 1);
}

int8_t RobotState::get_robot_y() {
  return constrain(y_state.load(), -1, 1);
}

void RobotState::set_robot_xy(int8_t x, int8_t y) {
  x_state = x;
  y_state = y;
}