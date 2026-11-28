#include <Arduino.h>
#include "Motor.h"
#include "Constants.h"
#include "Commands.h"
#include "Logger.h"

static uint8_t channel_count = 2;

using namespace Constants;
using namespace Motor;

#define CTRL Controller

Controller::Controller(uint8_t speed_pin, uint8_t dir_fwd_pin, uint8_t dir_bwd_pin, bool inverted) : speed_pin(speed_pin), dir_fwd_pin(dir_fwd_pin), dir_bwd_pin(dir_bwd_pin), inverted(inverted), speed_channel(channel_count++)
{

}

void Controller::init() {
  // Setup speed pin (the only one that needs to be accurate enough to warrant ledcSetup)
  uint32_t res = ledcSetup(speed_channel, MotorConstants::FREQUENCY_HZ, MotorConstants::RESOLUTION_BITS);
  Logger.printf("Motor on channel %u set up with frequency %uhz\n", speed_channel, res);
  ledcAttachPin(speed_pin, speed_channel);

  // Setup directional pins with basic high/low output
  pinMode(dir_fwd_pin, OUTPUT);
  pinMode(dir_bwd_pin, OUTPUT);
}

void Controller::setPWM(double duty, bool interpolate_duty) {
  duty = constrain(duty, -1, 1);
  if (inverted) {
    duty = duty * -1;
  }
  int sign = (duty > 0) - (duty < 0);
  if (duty != 0 && interpolate_duty) {
    duty = (sign * MotorConstants::MIN_MOTOR_DUTY_CYCLE_MAG) + (duty * (1 - MotorConstants::MIN_MOTOR_DUTY_CYCLE_MAG));
  }

  digitalWrite(dir_fwd_pin, duty > 0 ? HIGH : LOW);
  digitalWrite(dir_bwd_pin, duty < 0 ? HIGH : LOW);

  double mag = abs(constrain(duty, -1, 1));
  uint32_t output = mag * MotorConstants::MAX_PWM;
  // Logger.printf("Motor on ch[%u] output: %u\n", speed_channel, output);
  ledcWrite(speed_channel, output);
}

void Controller::setPWM(double duty) { setPWM(duty, true); };

void Controller::cancel() {
  ledcWrite(speed_channel, 0);
  digitalWrite(dir_fwd_pin, LOW);
  digitalWrite(dir_bwd_pin, LOW);
}