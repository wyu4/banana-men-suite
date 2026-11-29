#pragma once
#include <atomic>

namespace DataService {

  struct HeadingFilter {
    HeadingFilter(
      double gyro_noise_var, // R_GYRO
      double gyro_enc_base_noise, // R_DIFF_BASE
      double enc_distrust, // K_ENC
      double gyro_bias_drift, // Q_BIAS
      double track_vel_deadband_mps, // V_STOP
      double effective_track_w_m // W_EFF
    );

    void setup(double init_gyro_bias, double init_gyro_bias_distrust);

    double calculate_heading_from_encoder(double left, double right);

    void update(double velocity_left_m_s, double velocity_right_m_s, double gyro_rad_s);

    double get_estimated_heading();
    double get_estimated_heading_rate();

  private:
    const double GYRO_NOISE_VAR;
    const double GYRO_ENC_BASE_NOISE;
    const double ENC_DISTRUST;
    const double GYRO_BIAS_DRIFT;
    const double TRACK_VELOCITY_DEADBAND_M_PER_S;
    const double EFFECTIVE_TRACK_WIDTH_M;
    unsigned long last_micros = 0;
    double gyro_bias_estimate = 0;
    double gyro_bias_distrust = 0.0001;
    std::atomic<double> estimated_rad_s{ 0 };
    std::atomic<double> estimated_heading{ 0 };
  };

  struct PIDFController {
    PIDFController(double p, double i, double d, double f, double error_sum_limit);
    PIDFController(double p, double i, double d, double f);
    PIDFController(double p, double i, double d);
    void set_setpoint(double s);
    void set_setpoint(double s, double tolerance);
    void update(double p);
    double get_feedback();
    void reset_sum();
    bool is_at_setpoint();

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
    double f = 0;
    bool at_setpoint = false;
    unsigned long last_update_micros = 0;
  };

  struct VelocityController {
    VelocityController(double unit_per_s);
    void update();
    void set_goal(double goal);
    void reset();
    double get_position();
    double get_goal();

  private:
    double goal = 0;
    double position = 0;
    const double velocity;
    unsigned long last_micros = 0;
  };
}