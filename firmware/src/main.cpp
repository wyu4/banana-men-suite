#include <Arduino.h>
#include "NetworkService.h"
#include "Sensor.h"
#include "Commands.h"

using namespace Commands;

CommandScheduler scheduler;

// Command cmd("Test Command", []() {}, []() {}, []()
//             { return false; }, [](bool interrupted) {});
// WaitCommand cmd1(1000);
// WaitCommand cmd2(3000);
// PrintCommand cmd("Hello World!");
// ParallelCommandGroup pcmd({&cmd1, &cmd2}, true);
// SequentialCommandGroup gcmd({&pcmd, &cmd});

void setup()
{
  Serial.begin(115200);
  Sensor::Camera::init();
  NetworkService::start();
  scheduler.activate();

  // scheduler.schedule(&gcmd);
}

void loop()
{
  scheduler.loop();
}

void periodic()
{
}