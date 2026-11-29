#include "Robot.h"
#include "Commands.h"
#include "Logger.h"
#include "Sensor.h"
#include "Constants.h"
#include "CommandBuilders/CommandBuilders.h"

using namespace Commands;
using namespace Constants;

static CommandScheduler idle_scheduler;

void Robot::setup() {
  Sensor::IMU::init();
  SensorRegistry::register_imu();

  idle_scheduler.activate();
  idle_scheduler.schedule(IMUBuilder::build_periodic());
  // idle_scheduler.schedule(IMUBuilder::build_log_test());
  idle_scheduler.schedule(MotorBuilder::build_periodic());
  // idle_scheduler.schedule(MotorBuilder::build_push_test());
  // idle_scheduler.schedule(MotorBuilder::build_log_test());
}

void Robot::robot_periodic() {
  idle_scheduler.loop();
  // Logger.printf("Degrees: %.2f \n", left_encoder.read_deg());
}

void Robot::enable_init() {
  idle_scheduler.unschedule(StatusLightBuilder::build_disabled());
  idle_scheduler.schedule(StatusLightBuilder::build_enabled());
}

void Robot::disable_init() {
  auto sch = CommandScheduler::get_default();
  sch->unschedule_all();
  idle_scheduler.schedule(MotorBuilder::build_disable());

  idle_scheduler.unschedule(StatusLightBuilder::build_enabled());
  idle_scheduler.schedule(StatusLightBuilder::build_disabled());
}

void Robot::autonomous_init() {
  auto sch = CommandScheduler::get_default();
  sch->unschedule_all();
};

void Robot::autonomous_periodic() {};

void Robot::teleop_init() {
  auto sch = CommandScheduler::get_default();
  sch->unschedule_all();
  sch->schedule(MotorBuilder::build_teleop());
}


void Robot::teleop_periodic() {};

void Robot::idle_init() {
  auto sch = CommandScheduler::get_default();
  sch->unschedule_all();
  sch->schedule(MotorBuilder::build_idle());
};

void Robot::idle_periodic() {
  // Logger.println("Banana Bot is idle! This is proof!");
};