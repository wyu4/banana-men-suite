#pragma once
#include <esp_camera.h>

namespace NetworkService
{
  int start(void (*on_disconnect)() = nullptr);
  void end();
  void setCameraBuffer(camera_fb_t* fb);
}