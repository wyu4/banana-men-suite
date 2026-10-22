#pragma once
#include <Arduino.h>
#include <esp_camera.h>
#include <esp_http_server.h>
#include <esp_wifi.h>

namespace NetworkService
{
  int start(void (*on_disconnect)() = nullptr);
  void end();
  void setCameraBuffer(camera_fb_t* fb);
}