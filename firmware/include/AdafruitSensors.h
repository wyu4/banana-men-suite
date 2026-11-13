#pragma once
// Include this instead of <Adafruit_Sensor.h> / <Adafruit_MPU6050.h> directly.
//
// esp32-camera and Adafruit Unified Sensor both define `sensor_t`. Adafruit's is
// renamed to adafruit_sensor_t here so both can coexist in one translation unit.
// Note: avoid calling Adafruit's getSensor(), it won't link with the renamed type.
#include <esp_camera.h>

#define sensor_t adafruit_sensor_t
#include <Adafruit_Sensor.h>
#include <Adafruit_MPU6050.h>
#undef sensor_t
