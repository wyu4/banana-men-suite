#include "DataService.h"
#include <Arduino.h>

using namespace DataService;

PIDController::PIDController(double p, double i, double d, double error_sum_limit) : p(p), i(i), d(d), error_sum_limit(error_sum_limit) {

}


PIDController::PIDController(double p, double i, double d) : PIDController(p, i, d, -1) {

}

void PIDController::set_setpoint(double s, double tol) {
  setpoint = s;
  tolerance = tol;
}

void PIDController::set_setpoint(double s) { set_setpoint(s, 0); }

void PIDController::update(double measured) {
  position = measured;

  const double error = setpoint - position;
  if (last_update_micros == 0) {
    last_update_micros = micros();
    last_position = position;
    return;
  }

  const unsigned long now = micros();
  const double dt_s = (now - last_update_micros) * 0.000001;
  if (dt_s <= 0) return;
  last_update_micros = now;

  if (tolerance > 0 && abs(error) <= tolerance) {
    last_position = position;
    feedback = error_sum * i;
    return;
  }

  error_sum += error * dt_s;
  if (error_sum_limit > 0) {
    error_sum = constrain(error_sum, -error_sum_limit, error_sum_limit);
  }

  const double p_term = error * p;
  const double i_term = error_sum * i;
  const double d_term = ((last_position - position) / dt_s) * d;
  last_position = position;

  feedback = p_term + i_term + d_term;
}

double PIDController::get_feedback() {
  return feedback;
}