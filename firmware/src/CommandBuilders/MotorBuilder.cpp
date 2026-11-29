#include "CommandBuilders.h"
#include "Sensor.h"
#include "Constants.h"
#include "Logger.h"
#include "Motor.h"
#include "DataService.h"

using namespace Sensor;
using namespace Constants;

static Sensor::QuadratureEncoder* left_encoder = new Sensor::QuadratureEncoder(
  PinConstants::Motor::ENCODER_LEFT_A,
  PinConstants::Motor::ENCODER_LEFT_B,
  MotorConstants::LEFT_ENCODER_INVERTED
);

static Sensor::QuadratureEncoder* right_encoder = new Sensor::QuadratureEncoder(
  PinConstants::Motor::ENCODER_RIGHT_A,
  PinConstants::Motor::ENCODER_RIGHT_B,
  MotorConstants::RIGHT_ENCODER_INVERTED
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

static DataService::PIDFController left_pid_deg(MotorConstants::PIDF_LEFT_POSITION[0], MotorConstants::PIDF_LEFT_POSITION[1], MotorConstants::PIDF_LEFT_POSITION[2]);
static DataService::PIDFController right_pid_deg(MotorConstants::PIDF_RIGHT_POSITION[0], MotorConstants::PIDF_RIGHT_POSITION[1], MotorConstants::PIDF_RIGHT_POSITION[2]);

static DataService::PIDFController left_pid_deg_s(
  MotorConstants::PIDF_LEFT_VELOCITY[0],
  MotorConstants::PIDF_LEFT_VELOCITY[1],
  MotorConstants::PIDF_LEFT_VELOCITY[2],
  MotorConstants::PIDF_LEFT_VELOCITY[3],
  MotorConstants::PIDF_LEFT_VELOCITY[4]
);
static DataService::PIDFController right_pid_deg_s(
  MotorConstants::PIDF_RIGHT_VELOCITY[0],
  MotorConstants::PIDF_RIGHT_VELOCITY[1],
  MotorConstants::PIDF_RIGHT_VELOCITY[2],
  MotorConstants::PIDF_RIGHT_VELOCITY[3],
  MotorConstants::PIDF_RIGHT_VELOCITY[4]
);

static DataService::VelocityController left_teleop_rate_limiter(MotorConstants::TELEOP_MOTOR_DUTY_CYCLE_ACCEL_S);
static DataService::VelocityController right_teleop_rate_limiter(MotorConstants::TELEOP_MOTOR_DUTY_CYCLE_ACCEL_S);

static Command* periodic_cmd = new Command("Motor_Encoder/periodicCmd",
  []() {
    left_encoder->init();
    right_encoder->init();
    left_controller.init();
    right_controller.init();

    SensorRegistry::register_left_encoder(left_encoder);
    SensorRegistry::register_right_encoder(right_encoder);
  },
  []() {
    left_encoder->update();
    right_encoder->update();
    left_pid_deg.update(left_encoder->read_deg());
    right_pid_deg.update(right_encoder->read_deg());
    left_pid_deg_s.update(left_encoder->read_deg_per_sec());
    right_pid_deg_s.update(right_encoder->read_deg_per_sec());
    left_teleop_rate_limiter.update();
    right_teleop_rate_limiter.update();
  },
  []() {return false;},
  NULL);

static SequentialCommandGroup* log_test_cmd = new SequentialCommandGroup(
  "Motor_Encoder/logTestCmd",
  {
    new InstantCommand(
      []() {
        Logger.printf("Left/Right vel feedback: [%.4f][%.4f]\n", left_pid_deg_s.get_feedback(), right_pid_deg_s.get_feedback()
      );
    }),
    new WaitCommand(100)
  }, true);

static Command* idle_cmd = new Command("Motor_Encoder/Idle",
  NULL,
  []() {

    bool active = RobotState::get_robot_y() > 0;

    // Logger.printf("Received xy[%d][%d]\n", x, y);


    left_pid_deg.set_setpoint(0, MotorConstants::PIDF_POSITION_TOLERANCE);
    right_pid_deg.set_setpoint(0, MotorConstants::PIDF_POSITION_TOLERANCE);

    left_controller.setPWM(left_pid_deg.get_feedback());
    right_controller.setPWM(right_pid_deg.get_feedback());
  },
  []() {return false;},
  [](bool _) {
    left_controller.cancel();
    right_controller.cancel();
  });

static Command* teleop_duty_cmd = new Command("Motor_Encoder/Teleop",
  NULL,
  []() {

    float x = RobotState::get_robot_x() * MotorConstants::TELEOP_MOTOR_TURN_MULTIPLIER;
    float y = RobotState::get_robot_y();

    // Logger.printf("Received xy[%d][%d]\n", x, y);

    left_teleop_rate_limiter.set_goal(constrain((x + y), -1, 1) * MotorConstants::TELEOP_MOTOR_DUTY_CYCLE_MULTIPLIER);
    right_teleop_rate_limiter.set_goal(constrain((y - x), -1, 1) * MotorConstants::TELEOP_MOTOR_DUTY_CYCLE_MULTIPLIER);

    left_controller.setPWM(left_teleop_rate_limiter.get_position());
    right_controller.setPWM(right_teleop_rate_limiter.get_position());
    left_pid_deg.set_setpoint(left_encoder->read_deg());
    right_pid_deg.set_setpoint(right_encoder->read_deg());
    left_pid_deg_s.set_setpoint(left_encoder->read_deg_per_sec());
    right_pid_deg_s.set_setpoint(right_encoder->read_deg_per_sec());
  },
  []() {return false;},
  [](bool _) {
    left_controller.cancel();
    right_controller.cancel();
    left_pid_deg_s.set_setpoint(0);
    right_pid_deg_s.set_setpoint(0);
    left_teleop_rate_limiter.reset();
    right_teleop_rate_limiter.reset();
  });

static Command* teleop_pid_cmd = new Command("Motor_Encoder/Teleop",
  NULL,
  []() {
    float x = RobotState::get_robot_x() * MotorConstants::TELEOP_MOTOR_TURN_MULTIPLIER;
    float y = RobotState::get_robot_y();

    // Logger.printf("Received xy[%d][%d]\n", x, y);

    float left_mult = constrain((x + y), -1, 1) * MotorConstants::TELEOP_MOTOR_DUTY_CYCLE_MULTIPLIER;
    float right_mult = constrain((y - x), -1, 1) * MotorConstants::TELEOP_MOTOR_DUTY_CYCLE_MULTIPLIER;

    left_pid_deg_s.set_setpoint(left_mult * ChassisConstants::MAX_DEG_PER_S);
    right_pid_deg_s.set_setpoint(right_mult * ChassisConstants::MAX_DEG_PER_S);

    left_teleop_rate_limiter.set_goal(left_mult != 0 ? left_pid_deg_s.get_feedback() : 0);
    right_teleop_rate_limiter.set_goal(right_mult != 0 ? right_pid_deg_s.get_feedback() : 0);

    left_controller.setPWM(left_teleop_rate_limiter.get_position());
    right_controller.setPWM(right_teleop_rate_limiter.get_position());

    left_pid_deg.set_setpoint(left_encoder->read_deg());
    right_pid_deg.set_setpoint(right_encoder->read_deg());
  },
  []() {return false;},
  [](bool _) {
    left_controller.cancel();
    right_controller.cancel();
    left_teleop_rate_limiter.reset();
    right_teleop_rate_limiter.reset();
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

static InstantCommand* disable_cmd = new InstantCommand("Motor_Encoder/Disable",
  []() {
    left_controller.cancel();
    right_controller.cancel();
    left_pid_deg_s.set_setpoint(0);
    right_pid_deg_s.set_setpoint(0);
    left_pid_deg_s.reset_sum();
    right_pid_deg_s.reset_sum();
  }
);


Command* MotorBuilder::build_idle() {
  return idle_cmd;
}

Command* MotorBuilder::build_periodic() {
  return periodic_cmd;
}

SequentialCommandGroup* MotorBuilder::build_log_test() {
  return log_test_cmd;
}

Command* MotorBuilder::build_teleop() {
  return teleop_pid_cmd;
}

Command* MotorBuilder::build_push_test() {
  return pushbutton_test;
}

InstantCommand* MotorBuilder::build_disable() {
  return disable_cmd;
}