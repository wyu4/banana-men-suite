#include "DataService.h"
#include <Arduino.h>

using namespace DataService;

static void increase(std::atomic<double>* a, double n) {
  double old = a->load();
  double next = 0;
  do {
    next = old + n;
  } while (!a->compare_exchange_weak(old, next));
}

HeadingFilter::HeadingFilter(
  double gyro_noise_var,
  double gyro_enc_base_noise,
  double enc_distrust,
  double gyro_bias_drift,
  double track_vel_deadband_mps,
  double effective_track_w_m
) : GYRO_NOISE_VAR(gyro_noise_var), GYRO_ENC_BASE_NOISE(gyro_enc_base_noise), ENC_DISTRUST(enc_distrust), GYRO_BIAS_DRIFT(gyro_bias_drift), TRACK_VELOCITY_DEADBAND_M_PER_S(track_vel_deadband_mps), EFFECTIVE_TRACK_WIDTH_M(effective_track_w_m) {

};

void HeadingFilter::setup(double init_gyro_bias, double init_gyro_bias_distrust) {
  gyro_bias_estimate = init_gyro_bias;
  gyro_bias_distrust = init_gyro_bias_distrust;
  last_micros = micros();
}

double HeadingFilter::calculate_heading_from_encoder(double left, double right) {
  return (right - left) / EFFECTIVE_TRACK_WIDTH_M;
}

void HeadingFilter::update(double velocity_left_m_s, double velocity_right_m_s, double gyro_rad_s) {
  const unsigned long now = micros();
  const double dt_s = (now - last_micros) * 0.000001;
  if (dt_s <= 0) return;

  last_micros = now;

  gyro_bias_distrust += GYRO_BIAS_DRIFT * dt_s;

  // Get encoder's thoughts on heading n if robot SHOULD be stopped
  double encoder_turn_rate = calculate_heading_from_encoder(velocity_left_m_s, velocity_right_m_s);
  bool stopped = abs(velocity_left_m_s) < TRACK_VELOCITY_DEADBAND_M_PER_S && abs(velocity_right_m_s) < TRACK_VELOCITY_DEADBAND_M_PER_S;

  double bias;
  double noise;
  if (stopped) {
    // Stopped, bias is just whatever non-zero value gyro reads
    bias = gyro_rad_s;
    noise = GYRO_NOISE_VAR;
  }
  else {
    // Bias is the disagreement between gyro and encoders
    bias = gyro_rad_s - encoder_turn_rate;
    noise = GYRO_ENC_BASE_NOISE + ENC_DISTRUST * pow(encoder_turn_rate, 2);
  }

  // How much to trust new measurement, 0 being no, 1 being yes
  double trust = gyro_bias_distrust / (gyro_bias_distrust + noise);

  gyro_bias_estimate += trust * (bias - gyro_bias_estimate);
  gyro_bias_distrust *= (1 - trust);

  double new_rate = gyro_rad_s - gyro_bias_estimate;
  estimated_rad_s = new_rate;
  increase(&estimated_heading, new_rate * dt_s);
}

double HeadingFilter::get_estimated_heading() {
  return estimated_heading.load();
}

double HeadingFilter::get_estimated_heading_rate() {
  return estimated_rad_s.load();
}