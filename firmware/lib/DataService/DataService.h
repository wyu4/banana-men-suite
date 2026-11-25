#pragma once

namespace DataService {

  struct PIDController {
    PIDController(double p, double i, double d, double error_sum_limit);
    PIDController(double p, double i, double d);
    void set_setpoint(double s);
    void update(double p);
    double get_feedback();

  private:
    double position = 0;
    double setpoint = 0;
    double tolerance = 0;
    double error_sum_limit = 0;
    double error_sum = 0;
    double last_position = 0;
    double feedback = 0;
    double p = 0;
    double i = 0;
    double d = 0;
    unsigned long last_update_micros = 0;
  };

  struct VelocityController {
    VelocityController(double unit_per_s);
    void update();
    void set_goal(double goal);
    double get_position();
    double get_goal();

  private:
    double goal = 0;
    double position = 0;
    const double velocity;
    unsigned long last_micros = 0;
  };
}