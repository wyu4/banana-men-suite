#pragma once
#include <Arduino.h>
#include <esp_camera.h>
#include "AdafruitSensors.h"
#include <esp_wifi.h>

#define FPS_10 100
#define FPS_30 34
#define FPS_60 17

// Pin layouts: https://www.atomic14.com/esp32/modules/esp32-s3-wroom-1/

namespace Constants
{
  constexpr unsigned long LOOP_OVERRUN_THRESHOLD_MS = 20;
  constexpr uint16_t ADC_MAX = 4095;
  constexpr uint32_t WDT_PANIC_LOOP_TIMEOUT_S = 1;

  // Use UART port when writing to not interfere with encoders
  namespace PinConstants {
    constexpr uint8_t BATTERY_INPUT = 3;
    constexpr uint8_t STATUS_LIGHT_PIN = 1;

    namespace Motor {
      constexpr uint8_t MOTOR_LEFT_SPEED = 14;
      constexpr uint8_t MOTOR_RIGHT_SPEED = 41;
      constexpr uint8_t MOTOR_LEFT_DIR_FWD = 42;
      constexpr uint8_t MOTOR_LEFT_DIR_BWD = 47;
      constexpr uint8_t MOTOR_RIGHT_DIR_FWD = 38;
      constexpr uint8_t MOTOR_RIGHT_DIR_BWD = 39;

      constexpr uint8_t ENCODER_LEFT_A = 21;
      constexpr uint8_t ENCODER_LEFT_B = 40;
      constexpr uint8_t ENCODER_RIGHT_A = 19;
      constexpr uint8_t ENCODER_RIGHT_B = 20;
    }

    namespace Camera {
      // Connections for the 24-pin FPC connector
      // https://github.com/espressif/arduino-esp32/blob/master/libraries/ESP32/examples/Camera/CameraWebServer/camera_pins.h

      // ESP32 S3 WROOM (uses 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18)
      constexpr int XCLK_GPIO_NUM = 15;
      constexpr int SIOD_GPIO_NUM = 4;
      constexpr int SIOC_GPIO_NUM = 5;
      constexpr int RESET_GPIO_NUM = -1;
      constexpr int PWDN_GPIO_NUM = -1;
      constexpr int Y9_GPIO_NUM = 16;
      constexpr int Y8_GPIO_NUM = 17;
      constexpr int Y7_GPIO_NUM = 18;
      constexpr int Y6_GPIO_NUM = 12;
      constexpr int Y5_GPIO_NUM = 10;
      constexpr int Y4_GPIO_NUM = 8;
      constexpr int Y3_GPIO_NUM = 9;
      constexpr int Y2_GPIO_NUM = 11;
      constexpr int VSYNC = 6;
      constexpr int HREF = 7;
      constexpr int PCLK = 13;
    }

    namespace IMU {
      // These share the SIOD/SIOC pins with the OV3660
      // Make sure AD0 is pulled low
      constexpr uint8_t IMU_SDA = Camera::SIOD_GPIO_NUM;
      constexpr uint8_t IMU_SCL = Camera::SIOC_GPIO_NUM;
    }
  };

  namespace LoggerConstants
  {
    constexpr size_t LINE_CAPACITY = 256;
  };

  namespace MotorConstants
  {
    constexpr uint32_t LEFT_INVERTED = true;
    constexpr uint32_t RIGHT_INVERTED = true;
    constexpr uint32_t LEFT_ENCODER_INVERTED = true;
    constexpr uint32_t RIGHT_ENCODER_INVERTED = false;
    constexpr uint32_t FREQUENCY_HZ = 1000; // Hz
    constexpr uint8_t RESOLUTION_BITS = 8; // Bits
    const int MAX_PWM = powf(2, RESOLUTION_BITS) - 1;
    constexpr float MIN_MOTOR_DUTY_CYCLE_MAG = 0.27;
    constexpr float TELEOP_MOTOR_DUTY_CYCLE_MULTIPLIER = 1;
    constexpr float MOTOR_TURN_MULTIPLIER = 0.6;
    constexpr double TELEOP_MOTOR_DUTY_CYCLE_ACCEL_S = 1.5;

    constexpr double MOTOR_REDUCTION = 1.0 / 30.0; // How much output rotation per motor rotation
    constexpr uint16_t PULSES_PER_ROT = 11;
    constexpr uint16_t COUNTS_PER_ROT = PULSES_PER_ROT * 4;
    constexpr unsigned long VELOCITY_WINDOW_MS = 30;
  };

  namespace ChassisConstants
  {
    constexpr double TRACK_WIDTH_MM = 197.20;
    constexpr double SPROCKET_PITCH_MM = 12.43018;
    constexpr int SPROCKET_COUNT_MM = 12;
    constexpr double DIST_PER_SPROCKET_REV_MM = SPROCKET_COUNT_MM * SPROCKET_PITCH_MM;
    constexpr double DIST_PER_SPROCKET_REV_M = DIST_PER_SPROCKET_REV_MM / 1000.0f;
    constexpr double MAX_M_PER_S = 0.4;
    constexpr double MAX_DEG_PER_S = MAX_M_PER_S / DIST_PER_SPROCKET_REV_M * 360;

    constexpr double PIDF_LEFT_DEG[] = { 0.0015, 0, 0 };
    constexpr double PIDF_RIGHT_DEG[] = { 0.0015, 0, 0 };
    // const double PIDF_DEG_TOLERANCE = (10.0 / 360.0) * DIST_PER_SPROCKET_REV_M;
    constexpr double PIDF_DEG_TOLERANCE = (0.1 / DIST_PER_SPROCKET_REV_M) * 360.0;

    constexpr double PIDF_LEFT_DEG_S[] = { 0.0015, 0.0005, 0, 0.00077, 50 };
    constexpr double PIDF_RIGHT_DEG_S[] = { 0.0015, 0.0005, 0, 0.00077, 50 };
    // constexpr double PID_VELOCITY_TOLERANCE = 0;
    constexpr double PIDF_HEADING_RAD[] = { 1.23, 1.5, 0.0123, 0, 0.5 };
    constexpr double PIDF_HEADING_TOLERANCE = 3 * DEG_TO_RAD;

    namespace HeadingFilterConstants
    {
      const float R_GYRO = 2.54595e-07;
      const float R_DIFF_BASE = 1.07435e-06;
      const float K_ENC = 0.00439552;
      const float Q_BIAS = 3.26213e-10;
      const float V_STOP = 0.01;
      const float W_EFF = 0.256461;
    }
  }

  namespace NetworkConstants
  {
    constexpr wifi_bandwidth_t BANDWIDTH = WIFI_BW_HT20;
    constexpr size_t STACK_SIZE = 4096 * 3;
    // constexpr int WIFI_CHANNEL_WHITELIST[] = { 1, 6, 11 };
    constexpr int WIFI_CHANNEL_WHITELIST[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
    constexpr int MAX_CLIENTS = 1;
    constexpr uint8_t LOCAL_IP[] = { 10, 0, 0, 2 };
    constexpr uint8_t GATEWAY[] = { 10, 0, 0, 2 };
    constexpr uint8_t SUBNET[] = { 255, 255, 255, 0 };
    constexpr uint16_t SERVER_PORT = 80;
    constexpr uint16_t STREAM_PORT = 81;
    constexpr size_t STREAM_SEND_CAPACITY = 32 * 1024;
    constexpr size_t STREAM_HEADER_CAPACITY = 128;
    constexpr uint32_t STREAM_INTERVAL_MS = FPS_10;
    constexpr bool STREAM_NAGLE_ALGORITHM_DISABLED = true;
    constexpr uint16_t STREAM_SEND_TIMEOUT_S = 5; // tolerate brief Wi-Fi stalls mid-stream
    constexpr uint16_t STREAM_RECV_TIMEOUT_S = 5;
    constexpr uint32_t SLOW_SEND_THRESHOLD_MS = 200; // log stream frames that take longer than this to send
    constexpr bool EVICT_STALE = true;
    constexpr bool SSID_HIDDEN = false;
    const char* const ALLOWED_ORIGINS[] = {
        "http://10.0.0.2", "http://127.0.0.1:5500", "http://localhost:5173" };

    constexpr size_t API_METADATA_CAPACITY = 4096; // Roughly half is allocated for GitHub changes

    constexpr uint32_t SOCKET_METADATA_INTERVAL_MS = 200;
    constexpr size_t SOCKET_METADATA_CAPACITY = 256;
    constexpr size_t SOCKET_RECV_CHUNK_COUNT_CAPACITY = 16;
    constexpr unsigned long SOCKET_PING_STOP_TIMEOUT_MS = 300; // zero drive input after this long without a ping (socket stays open)
    constexpr unsigned long SOCKET_PING_CLOSE_TIMEOUT_MS = 3000; // close the websocket after this long without a ping
    constexpr unsigned long SOCKET_PING_CHECK_INT_MS = 100;

    // Command latency, measured as board millis() minus the timestamp the client stamped on
    // the command (the client estimates board time from the 'meta' packets).
    constexpr long SOCKET_CMD_IGNORE_LATENCY_MS = 150;  // drop 'xy'/'robotstate' commands older than this
    constexpr long SOCKET_CMD_DISABLE_LATENCY_MS = 500; // disable the robot if a command is older than this
    constexpr long SOCKET_CMD_FUTURE_TOLERANCE_MS = 100; // timestamps further ahead than this are treated as invalid
  };

  namespace CameraConstants
  {
    constexpr uint16_t CAMERA_PID = OV3660_PID;

    // Clock constexprants
    constexpr uint32_t XCLK_FREQ = 6000000;
    constexpr ledc_channel_t LEDC_CHANNEL = LEDC_CHANNEL_0;
    constexpr ledc_timer_t LEDC_TIMER = LEDC_TIMER_0;

    // Image constexprants
    constexpr pixformat_t FORMAT = PIXFORMAT_JPEG;
    constexpr framesize_t FRAME_SIZE = FRAMESIZE_QVGA;
    constexpr int OUTPUT_QUALITY = 12; // 0-63, lower = higher quality
    constexpr int FRAME_BUFFER_COUNT = 2;
    constexpr camera_fb_location_t FRAME_BUFFER_LOCATION = CAMERA_FB_IN_PSRAM;
    constexpr camera_grab_mode_t GRAB_MODE = CAMERA_GRAB_LATEST;
    constexpr bool FLIPPED = true;
    constexpr int BRIGHTNESS = 0;
    constexpr int SATURATION = 2;
  }

  namespace UltrasonicConstants
  {
    constexpr float SOUND_VEL_CM_MICRS = 0.0343;
    constexpr float RANGE_CM = 20;
    constexpr unsigned long TIMEOUT_ALLOWANCE_MICRS = 1000;
    constexpr unsigned long TIMEOUT_MICRS = (2 * RANGE_CM / SOUND_VEL_CM_MICRS) + TIMEOUT_ALLOWANCE_MICRS;
  }

  namespace IMUConstants {
    constexpr uint8_t I2C_ADDRESS = MPU6050_I2CADDR_DEFAULT;
    constexpr mpu6050_accel_range_t ACCEL_RANGE = MPU6050_RANGE_8_G;
    constexpr mpu6050_gyro_range_t GYRO_RANGE = MPU6050_RANGE_500_DEG;
    constexpr mpu6050_bandwidth_t FILTER_BANDWIDTH = MPU6050_BAND_21_HZ;
    constexpr unsigned int CALIBRATION_SAMPLE_NUM = 200;
    constexpr unsigned long INTERVAL_MS = 50;
  }

  namespace CommandConstants
  {
    constexpr size_t SCHEDULE_CAPACITY = 256;
    constexpr size_t GROUP_CAPACITY = 32; // Max number of commands in a command group
    const char DEFAULT_CMD_ALIAS[] = "Unnamed Command";
    const char DEFAULT_INSTANT_CMD_ALIAS[] = "Unnamed Instant Command";
  }

  namespace BatteryConstants {
    constexpr float MAX_VOLTAGE = 12.6;
    constexpr float DIVIDING_FACTOR = MAX_VOLTAGE / 3.0;
  }
}