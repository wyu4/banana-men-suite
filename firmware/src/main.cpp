#include <Arduino.h>
#include "NetworkService.h"
#include "Sensor.h"
#include "Commands.h"
#include <esp_task_wdt.h>
#include <Logger.h>

using namespace Commands;

CommandScheduler scheduler;

void setup()
{
  Serial.begin(115200);
  Sensor::Camera::init();
  NetworkService::start();

  Logger.printf("Command Scheduler's buffer requires %zu bytes of space.\n", scheduler.get_byte_size());

  scheduler.activate();

  // scheduler.schedule(&gcmd);
  esp_task_wdt_init(Constants::WDT_PANIC_LOOP_TIMEOUT_S, true);
  esp_task_wdt_add(NULL);
}

void periodic()
{
}

void loop()
{
  esp_task_wdt_reset();

  const unsigned long start_run = millis();
  scheduler.loop();
  periodic();

  const unsigned long delta = millis() - start_run;
  if (delta > Constants::LOOP_OVERRUN_THRESHOLD_MS)
  {
    Logger.printf("WARNING: Loop overran the recommended looping time of %lums (took %lums, panics at %ums).\n", Constants::LOOP_OVERRUN_THRESHOLD_MS, delta, Constants::WDT_PANIC_LOOP_TIMEOUT_S * 1000);
  }
}
