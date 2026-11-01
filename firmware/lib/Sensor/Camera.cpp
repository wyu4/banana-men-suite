#include "Sensor.h"
#include "Constants.h"
#include <Logger.h>

using namespace Constants;
using namespace Sensor;

int Camera::init()
{
  Logger.println("Configurring ESP_CAM...");

  // Mapping pins
  camera_config_t cam_config = {};
  cam_config.pin_pwdn = CameraConstants::PWDN_GPIO_NUM;
  cam_config.pin_reset = CameraConstants::RESET_GPIO_NUM;
  cam_config.pin_xclk = CameraConstants::XCLK_GPIO_NUM;
  cam_config.pin_sccb_sda = CameraConstants::SIOD_GPIO_NUM;
  cam_config.pin_sccb_scl = CameraConstants::SIOC_GPIO_NUM;
  cam_config.pin_d7 = CameraConstants::Y9_GPIO_NUM;
  cam_config.pin_d6 = CameraConstants::Y8_GPIO_NUM;
  cam_config.pin_d5 = CameraConstants::Y7_GPIO_NUM;
  cam_config.pin_d4 = CameraConstants::Y6_GPIO_NUM;
  cam_config.pin_d3 = CameraConstants::Y5_GPIO_NUM;
  cam_config.pin_d2 = CameraConstants::Y4_GPIO_NUM;
  cam_config.pin_d1 = CameraConstants::Y3_GPIO_NUM;
  cam_config.pin_d0 = CameraConstants::Y2_GPIO_NUM;
  cam_config.pin_vsync = CameraConstants::VSYNC;
  cam_config.pin_href = CameraConstants::HREF;
  cam_config.pin_pclk = CameraConstants::PCLK;

  // Configure clock
  cam_config.xclk_freq_hz = CameraConstants::XCLK_FREQ;
  cam_config.ledc_timer = CameraConstants::LEDC_TIMER;
  cam_config.ledc_channel = CameraConstants::LEDC_CHANNEL;

  // Configure image
  cam_config.pixel_format = CameraConstants::FORMAT;
  cam_config.frame_size = CameraConstants::FRAME_SIZE;
  cam_config.jpeg_quality = CameraConstants::OUTPUT_QUALITY;
  cam_config.fb_count = CameraConstants::FRAME_BUFFER_COUNT;
  cam_config.fb_location = CameraConstants::FRAME_BUFFER_LOCATION;
  cam_config.grab_mode = CameraConstants::GRAB_MODE;

  if (esp_camera_init(&cam_config) != ESP_OK)
  {
    Logger.println("Something went wrong while initializing the camera.");
    return 1;
  }
  Logger.println("Initiated ESP_CAM. Configuring sensor...");

  sensor_t* sensor = esp_camera_sensor_get();
  uint16_t detected_pid = sensor->id.PID;
  if (detected_pid != CameraConstants::CAMERA_PID)
  {
    Logger.printf("Camera PID [%d] does not match desired PID [%d].\n", detected_pid, CameraConstants::CAMERA_PID);
    return 1;
  }

  sensor->set_exposure_ctrl(sensor, 1);
  sensor->set_gain_ctrl(sensor, 1);
  sensor->set_vflip(sensor, CameraConstants::FLIPPED ? 1 : 0);
  sensor->set_brightness(sensor, CameraConstants::BRIGHTNESS);
  sensor->set_saturation(sensor, CameraConstants::SATURATION);

  Logger.printf("Camera sensor [%d] configured.\n", detected_pid);

  return 0;
}

camera_fb_t* Camera::borrow_frame_buffer()
{
  return esp_camera_fb_get();
}

void Camera::return_frame_buffer(camera_fb_t* frame_buffer)
{
  esp_camera_fb_return(frame_buffer);
}