#include <Arduino.h>
#include "Motor.h"
#include "Constants.h"
#include "Commands.h"

static uint8_t channel_count = 0;

using namespace Constants;
using namespace Motor;

#define CTRL Controller

Controller::Controller(uint8_t speed_pin, uint8_t dir_fwd_pin, uint8_t dir_bwd_pin, bool inverted) : speed_pin(speed_pin), dir_fwd_pin(dir_fwd_pin), dir_bwd_pin(dir_bwd_pin), inverted(inverted), speed_channel(channel_count++)
{

}

void Controller::init() {
  // Setup speed pin (the only one that needs to be accurate enough to warrant ledcSetup)
  ledcSetup(speed_channel, MotorConstants::FREQUENCY_HZ, MotorConstants::RESOLUTION_BITS);
  ledcAttachPin(speed_pin, speed_channel);

  // Setup directional pins with basic high/low output
  pinMode(dir_fwd_pin, OUTPUT);
  pinMode(dir_bwd_pin, OUTPUT);
}

void Controller::setPWM(float duty) {
  static const uint8_t HIGH_V = !inverted ? HIGH : LOW;
  static const uint8_t LOW_V = !inverted ? LOW : HIGH;

  digitalWrite(dir_fwd_pin, duty > 0 ? HIGH_V : LOW_V);
  digitalWrite(dir_bwd_pin, duty < 0 ? HIGH_V : LOW_V);

  float mag = abs(duty);
  ledcWrite(speed_pin, mag * MotorConstants::MAX_PWM);
}

void Controller::cancel() {
  ledcWrite(speed_pin, 0);
  digitalWrite(dir_fwd_pin, LOW);
  digitalWrite(dir_bwd_pin, LOW);
}