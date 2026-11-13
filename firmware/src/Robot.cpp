#include "Robot.h"
#include "Commands.h"
#include "Logger.h"
#include "Sensor.h"
#include "CommandBuilders/CommandBuilders.h"

using namespace Commands;

void Robot::setup() {
  Sensor::IMU::init();
}

void Robot::robot_periodic() {

}

void Robot::enable_init() {
  CommandScheduler::get_default()->schedule(IMUBuilder::build_periodic());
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