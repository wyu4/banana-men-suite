#include "DataService.h"
#include <Arduino.h>

using namespace DataService;

PIDFController::PIDFController(double p, double i, double d, double f, double error_sum_limit) : p(p), i(i), d(d), f(f), error_sum_limit(error_sum_limit) {

}

PIDFController::PIDFController(double p, double i, double d, double f) : PIDFController(p, i, d, f, 0) {

}

PIDFController::PIDFController(double p, double i, double d) : PIDFController(p, i, d, 0) {

}

void PIDFController::set_setpoint(double s, double tol) {
  setpoint = s;
  tolerance = tol;
  at_setpoint = tolerance > 0 && abs(s - position) <= tolerance;
}

void PIDFController::set_setpoint(double s) { set_setpoint(s, 0); }

void PIDFController::update(double measured) {
  position = measured;

  const double error = setpoint - position;
  if (last_update_micros == 0) {
    last_update_micros = micros();
    last_position = position;
    return;
  }

  const unsigned long now = micros();
  const double dt_s = (now - last_update_micros) * 0.000001;
  const double f_term = (setpoint * f);
  if (dt_s <= 0) return;
  last_update_micros = now;

  at_setpoint = tolerance > 0 && abs(error) <= tolerance;
  if (at_setpoint) {
    last_position = position;
    feedback = error_sum * i + f_term;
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

  feedback = p_term + i_term + d_term + f_term;
}

double PIDFController::get_feedback() {
  return feedback;
}

void PIDFController::reset_sum() {
  error_sum = 0;
}

bool PIDFController::is_at_setpoint() {
  return at_setpoint;
}