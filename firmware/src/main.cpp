#include <Arduino.h>
#include "Network.h"
#include "Sensor.h"
#include "Commands.h"

using namespace Commands;

CommandScheduler scheduler;

Command cmd("Test Command", []() {}, []() {}, []()
            { return false; }, [](bool interrupted) {});

void setup()
{
  Serial.begin(115200);
  Sensor::Camera::init();
  Network::start();
  scheduler.activate();

  scheduler.schedule(&cmd);
}

void loop()
{
  scheduler.loop();
  delay(20);
}