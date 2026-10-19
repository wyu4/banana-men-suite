#pragma once
#include <Arduino.h>
#include <esp_camera.h>
#include <esp_wifi.h>

#define FPS_10 100
#define FPS_30 34
#define FPS_60 17

namespace Constants
{
  namespace MotorConstants
  {
    const uint32_t DEFAULT_FREQUENCY = 50; // Hz
    const uint8_t DEFAULT_RESOLUTION = 11; // Bits
    const int PWM_MIN = 1000;              // Minimum pulse width in microseconds
    const int PWM_MAX = 2000;              // Maximum pulse width in microseconds
  };

  namespace NetworkConstants
  {
    const wifi_bandwidth_t BANDWIDTH = WIFI_BW_HT20;
    const size_t STACK_SIZE = 4096 * 3;
    const int WIFI_CHANNEL = 6;
    const int MAX_CLIENTS = 1;
    const uint8_t LOCAL_IP[] = {10, 0, 0, 2};
    const uint8_t GATEWAY[] = {10, 0, 0, 2};
    const uint8_t SUBNET[] = {255, 255, 255, 0};
    const uint16_t SERVER_PORT = 80;
    const uint16_t STREAM_PORT = 81;
    const size_t STREAM_SEND_CAPACITY = 32 * 1024;
    const size_t STREAM_HEADER_CAPACITY = 128;
    const uint32_t STREAM_INTERVAL_MS = FPS_30;
    const bool STREAM_NAGLE_ALGORITHM_DISABLED = true;
    const uint16_t STREAM_SEND_TIMEOUT_S = 5; // tolerate brief Wi-Fi stalls mid-stream
    const uint16_t STREAM_RECV_TIMEOUT_S = 5;
    const uint32_t SLOW_SEND_THRESHOLD_MS = 200; // log stream frames that take longer than this to send
    const bool EVICT_STALE = true;
    const bool SSID_HIDDEN = false;
    const char *const ALLOWED_ORIGINS[] = {
        "http://10.0.0.2", "http://127.0.0.1:5500", "http://localhost:5173"};
  };

  namespace CameraConstants
  {
    const uint16_t CAMERA_PID = OV3660_PID;

    // Connections for the 24-pin FPC connector
    // https://github.com/espressif/arduino-esp32/blob/master/libraries/ESP32/examples/Camera/CameraWebServer/camera_pins.h
    const int XCLK_GPIO_NUM = 15;
    const int SIOD_GPIO_NUM = 4;
    const int SIOC_GPIO_NUM = 5;
    const int RESET_GPIO_NUM = -1;
    const int PWDN_GPIO_NUM = -1;
    const int Y9_GPIO_NUM = 16;
    const int Y8_GPIO_NUM = 17;
    const int Y7_GPIO_NUM = 18;
    const int Y6_GPIO_NUM = 12;
    const int Y5_GPIO_NUM = 10;
    const int Y4_GPIO_NUM = 8;
    const int Y3_GPIO_NUM = 9;
    const int Y2_GPIO_NUM = 11;
    const int VSYNC = 6;
    const int HREF = 7;
    const int PCLK = 13;

    // Clock constants
    const uint32_t XCLK_FREQ = 20000000;
    const ledc_channel_t LEDC_CHANNEL = LEDC_CHANNEL_0;
    const ledc_timer_t LEDC_TIMER = LEDC_TIMER_0;

    // Image constants
    const pixformat_t FORMAT = PIXFORMAT_JPEG;
    const framesize_t FRAME_SIZE = FRAMESIZE_QVGA;
    const int OUTPUT_QUALITY = 20; // 0-63, lower = higher quality
    const int FRAME_BUFFER_COUNT = 2;
    const camera_fb_location_t FRAME_BUFFER_LOCATION = CAMERA_FB_IN_PSRAM;
    const camera_grab_mode_t GRAB_MODE = CAMERA_GRAB_LATEST;
    const bool FLIPPED = true;
    const int BRIGHTNESS = 0;
    const int SATURATION = -1;
  }
}