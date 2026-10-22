#include <Arduino.h>
#include "NetworkService.h"
#include "Sensor.h"
#include "Commands.h"

using namespace Commands;

CommandScheduler scheduler;

// Command cmd("Test Command", []() {}, []() {}, []()
//             { return false; }, [](bool interrupted) {});
PrintCommand cmd1("Hello World!");
WaitCommand cmd2(1000);
PrintCommand cmd3("Hello World again!");
ParallelCommandGroup pcmd({&cmd1, &cmd2, &cmd3});
PrintCommand cmd4("Parallel Command finished!");
SequentialCommandGroup gcmd({&pcmd, &cmd4});

void setup()
{
  Serial.begin(115200);
  Sensor::Camera::init();
  NetworkService::start();
  scheduler.activate();

  scheduler.schedule(&gcmd);
}

void loop()
{
  scheduler.loop();
}

void periodic()
{
}