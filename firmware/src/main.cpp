#include <Arduino.h>
#include "NetworkService.h"
#include "Sensor.h"
#include "Commands.h"
#include <esp_task_wdt.h>
#include <Logger.h>
#include "Robot.h"
// #include "soc/soc.h"
// #include "soc/rtc_cntl_reg.h"

using namespace Commands;
#define Phase RobotState::Phase

void setup()
{
  // WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  pinMode(Constants::PinConstants::STATUS_LIGHT_PIN, OUTPUT);
  analogWrite(Constants::PinConstants::STATUS_LIGHT_PIN, 0);

  delay(1000);
  Serial.begin(115200);
  Serial.println("==========================================");

  // Sensor::Camera::init();
  NetworkService::start();

  Logger.printf("Command Scheduler's buffer consumed %zu bytes of space.\n", scheduler->get_byte_size());

  Robot::setup();

  esp_task_wdt_init(Constants::WDT_PANIC_LOOP_TIMEOUT_S, true);
  esp_task_wdt_add(NULL);

  Robot::disable_init();
}

void periodic()
{
  static bool previous_enabled = false;
  static Phase previous_phase = Phase::NONE;

  const bool enabled = RobotState::get_robot_enabled();
  const Phase phase = RobotState::get_robot_phase();

  if (enabled != previous_enabled) {
    previous_enabled = enabled;

    if (enabled) {
      scheduler->activate();
      Robot::enable_init();
      Logger.println(">>>>>>>>>> [Commands enabled]");
    }
    else {
      scheduler->deactivate();
      Robot::disable_init();
      previous_phase = Phase::NONE;
      Logger.println(">>>>>>>>>> [Commands disabled]");
    }
  }

  Robot::robot_periodic();

  if (!enabled) return;

  if (phase != previous_phase) {
    previous_phase = phase;
    switch (phase) {
    case Phase::IDLE: Logger.println(">>>>>>>>>> [Idle init]"); Robot::idle_init(); break;
    case Phase::TELEOP: Logger.println(">>>>>>>>>> [Teleop init]"); Robot::teleop_init(); break;
    case Phase::AUTO: Logger.println(">>>>>>>>>> [Autonomous init]"); Robot::autonomous_init(); break;
    }
  }

  switch (phase) {
  case Phase::IDLE: Robot::idle_periodic(); break;
  case Phase::TELEOP: Robot::teleop_periodic(); break;
  case Phase::AUTO: Robot::autonomous_periodic(); break;
  }

  scheduler->loop();
}

void loop()
{
  esp_task_wdt_reset();

  const unsigned long start_run = millis();

  periodic();

  const unsigned long delta = millis() - start_run;
  if (delta > Constants::LOOP_OVERRUN_THRESHOLD_MS)
  {
    Logger.printf("WARNING: Loop overran the recommended looping time of %lums (took %lums, panics at %ums).\n", Constants::LOOP_OVERRUN_THRESHOLD_MS, delta, Constants::WDT_PANIC_LOOP_TIMEOUT_S * 1000);
    // } else {
    //   Logger.printf("Loop run: %lums\n", delta);
  }
}
