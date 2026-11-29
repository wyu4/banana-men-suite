#pragma once

#include <esp_camera.h>
#include <Arduino.h>
#include <atomic>
#include "AdafruitSensors.h"
#include <ESP32Encoder.h>

namespace Sensor
{
  struct Camera
  {
    static int init();
    static camera_fb_t* borrow_frame_buffer();
    static void return_frame_buffer(camera_fb_t* frame_buffer);
  };

  struct QuadratureEncoder
  {
    QuadratureEncoder(uint8_t pin_a, uint8_t pin_b, bool inverted);
    QuadratureEncoder(uint8_t pin_a, uint8_t pin_b);
    void init();
    void update();
    double read_rotations();
    double read_deg();
    double read_rad();
    double read_rotations_per_sec();
    double read_deg_per_sec();
    double read_rad_per_sec();

    double read_m();
    double read_m_per_s();

  private:
    const uint8_t ch_a;
    const uint8_t ch_b;
    const int8_t inversion_multiplier;
    ESP32Encoder encoder;
    std::atomic<int32_t> counts{ 0 };
    std::atomic<float> counts_per_sec{ 0 };
    unsigned long last_micros = 0;
    int32_t window_start_counts = 0;

  };

  struct Battery
  {
    // static void init();
    static float read_voltage();
  };

  struct IMU
  {
    static void init();
    static void periodic();
    static sensors_vec_t get_acceleration();
    static sensors_vec_t get_gyro();
    static float get_yaw_rad();
    static float get_yaw_rad_per_s();
    static float get_temperature_c();
    static float get_init_bias();
  };
}

namespace SensorRegistry {
  Sensor::QuadratureEncoder* get_left_encoder();
  Sensor::QuadratureEncoder* get_right_encoder();
  void register_left_encoder(Sensor::QuadratureEncoder* enc);
  void register_right_encoder(Sensor::QuadratureEncoder* enc);
  void register_imu();
  bool imu_is_registered();
  void initialize_heading_filter();
  double get_filtered_heading();
  double get_filtered_heading_rate();
  void update_filtered_heading();
}