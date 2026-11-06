#include "Robot.h"
#include "Commands.h"
#include "Logger.h"

using namespace Commands;

void Robot::setup() {

}

void Robot::autonomous_init(CommandScheduler* scheduler) {

};

void Robot::autonomous_periodic() {};

void Robot::teleop_init(CommandScheduler* scheduler) {

}


void Robot::teleop_periodic() {};

void Robot::idle_init() {
};

void Robot::idle_periodic() {
  Logger.println("Banana Bot is idle! This is proof!");
};