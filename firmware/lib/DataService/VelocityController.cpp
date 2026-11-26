#include "DataService.h"
#include <Arduino.h>

using namespace DataService;

VelocityController::VelocityController(double unit_per_s) : velocity(unit_per_s) {}

void VelocityController::set_goal(double goal) {
  this->goal = goal;
}

double VelocityController::get_goal() {
  return goal;
}

void VelocityController::reset() {
  goal = 0;
  position = 0;
}


void VelocityController::update() {
  const unsigned long now = micros();
  const double dt_s = (now - last_micros) * 0.000001;
  last_micros = now;

  if (goal == position) return;

  const double error = goal - position;
  const double incr = velocity * dt_s;
  if (error > 0) {
    position += incr;
    if (position > goal) {
      position = goal;
    }
  }
  else {
    position -= incr;
    if (position < goal) {
      position = goal;
    }
  }
}

double VelocityController::get_position() {
  return position;
}