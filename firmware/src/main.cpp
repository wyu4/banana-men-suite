#include <Arduino.h>
#include "NetworkService.h"
#include "Sensor.h"
#include "Commands.h"
#include <esp_task_wdt.h>
#include <Logger.h>

using namespace Commands;

CommandScheduler scheduler;

// PrintCommand declareCycleCmd("Cycle");
// InstantCommand setLowCmd([]()
//                          { Sensor::Ultrasonic::trig_low(); });
// InstantCommand setHighCmd([]()
//                           { Sensor::Ultrasonic::trig_high(); });
// WaitCommandMicros wait2(2);
// WaitCommandMicros wait10(10);
// WaitCommand waitCycle(250);
// InstantCommand readCmd([]()
//                        { Logger.printf("Distance: %.2fcm\n", Sensor::Ultrasonic::read_dist_cm()); });
// SequentialCommandGroup ultrasonicTest("Ultrasonic test",
//                                 {&setLowCmd, &setHighCmd, &wait10, &setLowCmd, &readCmd, &waitCycle},
//                                 true);

void setup()
{
  Serial.begin(115200);
  Serial.println("==========================================");

  Sensor::Camera::init();
  NetworkService::start();

  Logger.printf("Command Scheduler's buffer requires %zu bytes of space.\n", scheduler.get_byte_size());

  Sensor::Ultrasonic::init();
  scheduler.activate();

  // scheduler.schedule(&gcmd);
  esp_task_wdt_init(Constants::WDT_PANIC_LOOP_TIMEOUT_S, true);
  esp_task_wdt_add(NULL);
  // scheduler.schedule(&ultrasonicTest);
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
    // } else {
    //   Logger.printf("Loop run: %lums\n", delta);
  }
}
