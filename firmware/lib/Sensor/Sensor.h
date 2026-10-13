#pragma once

#include <esp_camera.h>

namespace Sensor
{
  struct Camera
  {
    static int init();
    static camera_fb_t* borrow_frame_buffer();
    static void return_frame_buffer(camera_fb_t* frame_buffer);
  };
}