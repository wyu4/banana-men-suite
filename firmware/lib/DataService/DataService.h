#pragma once

namespace DataService {
  struct IMUState {
    IMUState(float theta, float rate, float bias);
    IMUState();
    float theta;
    float rate;
    float bias;
  };

  struct PIDController {
    PIDController(float p, float i, float d);

  private:
    float p = 0;
    float i = 0;
    float d = 0;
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