#include "Sensor.h"
#include "Constants.h"
#include <Logger.h>

#define trig_pin PinConstants::Ultrasonic::ULTRASONIC_TRIG
#define echo_pin PinConstants::Ultrasonic::ULTRASONIC_ECHO

using namespace Constants;
using namespace Sensor;

void Ultrasonic::init()
{
  pinMode(trig_pin, OUTPUT);
  pinMode(echo_pin, INPUT);
  digitalWrite(trig_pin, LOW);
}

void Ultrasonic::trig_high()
{
  digitalWrite(trig_pin, HIGH);
}

void Ultrasonic::trig_low()
{
  digitalWrite(trig_pin, LOW);
}

float Ultrasonic::read_dist_cm()
{
  return pulseIn(echo_pin, HIGH, UltrasonicConstants::TIMEOUT_MICRS) * UltrasonicConstants::SOUND_VEL_CM_MICRS / 2;
}