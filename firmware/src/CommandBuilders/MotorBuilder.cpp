#include "CommandBuilders.h"
#include "Sensor.h"
#include "Constants.h"
#include "Logger.h"
#include "Motor.h"

using namespace Sensor;
using namespace Constants;

static Sensor::QuadratureEncoder left_encoder(
  PinConstants::Motor::ENCODER_LEFT_A,
  PinConstants::Motor::ENCODER_LEFT_B,
  MotorConstants::LEFT_INVERTED
);

static Sensor::QuadratureEncoder right_encoder(
  PinConstants::Motor::ENCODER_RIGHT_A,
  PinConstants::Motor::ENCODER_RIGHT_B,
  MotorConstants::RIGHT_INVERTED
);

static Motor::Controller left_controller(
  PinConstants::Motor::MOTOR_LEFT_SPEED,
  PinConstants::Motor::MOTOR_LEFT_DIR_FWD,
  PinConstants::Motor::MOTOR_LEFT_DIR_BWD,
  MotorConstants::LEFT_INVERTED
);

static Motor::Controller right_controller(
  PinConstants::Motor::MOTOR_RIGHT_SPEED,
  PinConstants::Motor::MOTOR_RIGHT_DIR_FWD,
  PinConstants::Motor::MOTOR_RIGHT_DIR_BWD,
  MotorConstants::RIGHT_INVERTED
);

static Command* periodic_cmd = new Command("Motor_Encoder/periodicCmd",
  []() {
    left_encoder.init();
    right_encoder.init();
    left_controller.init();
    right_controller.init();
  },
  []() {
    left_encoder.update();
    right_encoder.update();
  },
  []() {return false;},
  NULL);

static SequentialCommandGroup* log_test_cmd = new SequentialCommandGroup(
  "Motor_Encoder/logTestCmd",
  {
    new InstantCommand(
      []() {
      Logger.printf("Deg: [%.2f], Deg/Sec: [%.2f]\n", left_encoder.read_deg(), left_encoder.read_deg_per_sec());
    }),
    new WaitCommand(250)
  }, true);

static Command* teleop_cmd = new Command("Motor_Encoder/Teleop",
  NULL,
  []() {

    int8_t x = RobotPhase::get_robot_x();
    int8_t y = RobotPhase::get_robot_y();

    // Logger.printf("Received xy[%d][%d]\n", x, y);

    left_controller.setPWM(constrain((x + y), -1, 1) * MotorConstants::MOTOR_SPEED);
    right_controller.setPWM(constrain((y - x), -1, 1) * MotorConstants::MOTOR_SPEED);
  },
  []() {return false;},
  [](bool _) {
    left_controller.cancel();
    right_controller.cancel();
  });

static Command* pushbutton_test = new Command("Motor_Encoder/PushButtonTest",
  []() {
    pinMode(1, INPUT_PULLDOWN);
  },
  []() {
    bool should_run = digitalRead(1) == HIGH;
    // Logger.printf("Should run: [%s]\n", should_run ? "y" : "n");
    left_controller.setPWM(should_run ? 1 : 0);
  },
  []() {return false;},
  [](bool _) {
    left_controller.cancel();
    right_controller.cancel();
  }
);

Command* MotorBuilder::build_periodic() {
  return periodic_cmd;
}

SequentialCommandGroup* MotorBuilder::build_log_test() {
  return log_test_cmd;
}

Command* MotorBuilder::build_teleop() {
  return teleop_cmd;
}

Command* MotorBuilder::build_push_test() {
  return pushbutton_test;
}