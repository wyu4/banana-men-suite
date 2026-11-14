#include "Robot.h"
#include "Commands.h"
#include "Logger.h"
#include "Sensor.h"
#include "CommandBuilders/CommandBuilders.h"

using namespace Commands;

static CommandScheduler idle_scheduler;

void Robot::setup() {
  Sensor::IMU::init();

  idle_scheduler.activate();
  idle_scheduler.schedule(IMUBuilder::build_periodic());
  idle_scheduler.schedule(IMUBuilder::build_log_test());
}

void Robot::robot_periodic() {
  idle_scheduler.loop();
}

void Robot::enable_init() {

}

void Robot::disable_init() {

}

void Robot::autonomous_init() {

};

void Robot::autonomous_periodic() {};

void Robot::teleop_init() {

}


void Robot::teleop_periodic() {};

void Robot::idle_init() {
};

void Robot::idle_periodic() {
  Logger.println("Banana Bot is idle! This is proof!");
};