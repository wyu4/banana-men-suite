#pragma once
#include <Arduino.h>

namespace Motor
{
  struct Controller
  {
    Controller(uint8_t speed_pin, uint8_t dir_fwd_pin, uint8_t dir_bwd_pin, bool inverted);
    void init();
    void setPWM(double duty);
    void setPWM(double duty, bool interpolate);
    void cancel();

  private:
    const bool inverted;
    const uint8_t speed_pin;
    const uint8_t dir_fwd_pin;
    const uint8_t dir_bwd_pin;
    const uint8_t speed_channel;
  };
}