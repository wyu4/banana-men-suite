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
  cam_config.pin_pwdn = PinConstants::Camera::PWDN_GPIO_NUM;
  cam_config.pin_reset = PinConstants::Camera::RESET_GPIO_NUM;
  cam_config.pin_xclk = PinConstants::Camera::XCLK_GPIO_NUM;
  cam_config.pin_sccb_sda = PinConstants::Camera::SIOD_GPIO_NUM;
  cam_config.pin_sccb_scl = PinConstants::Camera::SIOC_GPIO_NUM;
  cam_config.pin_d7 = PinConstants::Camera::Y9_GPIO_NUM;
  cam_config.pin_d6 = PinConstants::Camera::Y8_GPIO_NUM;
  cam_config.pin_d5 = PinConstants::Camera::Y7_GPIO_NUM;
  cam_config.pin_d4 = PinConstants::Camera::Y6_GPIO_NUM;
  cam_config.pin_d3 = PinConstants::Camera::Y5_GPIO_NUM;
  cam_config.pin_d2 = PinConstants::Camera::Y4_GPIO_NUM;
  cam_config.pin_d1 = PinConstants::Camera::Y3_GPIO_NUM;
  cam_config.pin_d0 = PinConstants::Camera::Y2_GPIO_NUM;
  cam_config.pin_vsync = PinConstants::Camera::VSYNC;
  cam_config.pin_href = PinConstants::Camera::HREF;
  cam_config.pin_pclk = PinConstants::Camera::PCLK;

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

  sensor->set_exposure_ctrl(sensor, 0);
  sensor->set_gain_ctrl(sensor, 0);
  sensor->set_aec_value(sensor, 1200);
  sensor->set_agc_gain(sensor, 10);
  sensor->set_vflip(sensor, CameraConstants::FLIPPED ? 1 : 0);
  sensor->set_brightness(sensor, CameraConstants::BRIGHTNESS);
  sensor->set_saturation(sensor, CameraConstants::SATURATION);
  sensor->set_contrast(sensor, 1);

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