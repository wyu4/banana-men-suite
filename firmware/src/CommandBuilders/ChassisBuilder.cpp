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

static DataService::PIDFController left_pid_deg(ChassisConstants::PIDF_LEFT_DEG[0], ChassisConstants::PIDF_LEFT_DEG[1], ChassisConstants::PIDF_LEFT_DEG[2]);
static DataService::PIDFController right_pid_deg(ChassisConstants::PIDF_RIGHT_DEG[0], ChassisConstants::PIDF_RIGHT_DEG[1], ChassisConstants::PIDF_RIGHT_DEG[2]);

static DataService::PIDFController left_pid_deg_s(
  ChassisConstants::PIDF_LEFT_DEG_S[0],
  ChassisConstants::PIDF_LEFT_DEG_S[1],
  ChassisConstants::PIDF_LEFT_DEG_S[2],
  ChassisConstants::PIDF_LEFT_DEG_S[3],
  ChassisConstants::PIDF_LEFT_DEG_S[4]
);
static DataService::PIDFController right_pid_deg_s(
  ChassisConstants::PIDF_RIGHT_DEG_S[0],
  ChassisConstants::PIDF_RIGHT_DEG_S[1],
  ChassisConstants::PIDF_RIGHT_DEG_S[2],
  ChassisConstants::PIDF_RIGHT_DEG_S[3],
  ChassisConstants::PIDF_RIGHT_DEG_S[4]
);

static DataService::PIDFController heading_pid_rad(
  ChassisConstants::PIDF_HEADING_RAD[0],
  ChassisConstants::PIDF_HEADING_RAD[1],
  ChassisConstants::PIDF_HEADING_RAD[2],
  ChassisConstants::PIDF_HEADING_RAD[3],
  ChassisConstants::PIDF_HEADING_RAD[4]
);

static DataService::VelocityController left_teleop_rate_limiter(MotorConstants::TELEOP_MOTOR_DUTY_CYCLE_ACCEL_S);
static DataService::VelocityController right_teleop_rate_limiter(MotorConstants::TELEOP_MOTOR_DUTY_CYCLE_ACCEL_S);

namespace AutoBuilder {
  Command* build_move_m(double m) {
    return new Command(
      [m]() {
        double left_goal = (left_encoder->read_m() + m) / ChassisConstants::DIST_PER_SPROCKET_REV_M * 360.0;
        double right_goal = (right_encoder->read_m() + m) / ChassisConstants::DIST_PER_SPROCKET_REV_M * 360.0;

        left_pid_deg.reset_sum();
        right_pid_deg.reset_sum();

        left_pid_deg.set_setpoint(left_goal, ChassisConstants::PIDF_DEG_TOLERANCE);
        right_pid_deg.set_setpoint(right_goal, ChassisConstants::PIDF_DEG_TOLERANCE);
      },
      []() {
        left_teleop_rate_limiter.set_goal(constrain(left_pid_deg.get_feedback(), -1, 1));
        right_teleop_rate_limiter.set_goal(constrain(right_pid_deg.get_feedback(), -1, 1));
        left_controller.setPWM(left_teleop_rate_limiter.get_position());
        right_controller.setPWM(right_teleop_rate_limiter.get_position());
      },
      []() {
        return left_pid_deg.is_at_setpoint() && right_pid_deg.is_at_setpoint() && left_encoder->read_m_per_s() == 0 && right_encoder->read_m_per_s() == 0;
      },
      [](bool _) {
        // if (interrupted) {
        //   left_teleop_rate_limiter.reset();
        //   right_teleop_rate_limiter.reset();
        //   left_controller.cancel();
        //   right_controller.cancel();
        // }
        left_teleop_rate_limiter.reset();
        right_teleop_rate_limiter.reset();
        left_controller.cancel();
        right_controller.cancel();
      }
    );
  };

  Command* build_turn_to_deg(double deg, bool increment) {
    double rad = deg * DEG_TO_RAD;
    return new Command(
      [rad, increment]() {
        double goal = rad;
        if (increment) {
          goal = SensorRegistry::get_filtered_heading() + rad;
        }
        heading_pid_rad.reset_sum();
        heading_pid_rad.set_setpoint(goal, ChassisConstants::PIDF_HEADING_TOLERANCE);
      },
      []() {
        double fb = heading_pid_rad.get_feedback();
        double left_mult = fb >= 0 ? MotorConstants::MOTOR_TURN_MULTIPLIER : 1;
        double right_mult = fb <= 0 ? MotorConstants::MOTOR_TURN_MULTIPLIER : 1;
        left_teleop_rate_limiter.set_goal(constrain(-fb, -1, 1) * left_mult);
        right_teleop_rate_limiter.set_goal(constrain(fb, -1, 1) * right_mult);

        left_controller.setPWM(left_teleop_rate_limiter.get_position());
        right_controller.setPWM(right_teleop_rate_limiter.get_position());
      },
      []() {
        return heading_pid_rad.is_at_setpoint() && fabs(SensorRegistry::get_filtered_heading_rate()) < 0.1;
      },
      [](bool _) {
        // if (interrupted) {

        // }
        left_teleop_rate_limiter.reset();
        right_teleop_rate_limiter.reset();
        left_controller.cancel();
        right_controller.cancel();
      }

    );
  }
};

static ParallelCommandGroup* periodic_cmd = new ParallelCommandGroup(
  "Chassis/Periodic", {
  new SequentialCommandGroup("Chassis/IMU/periodicCmd",{
    new InstantCommand(
      []() {
        IMU::periodic();
      }
    ),
    new WaitCommand(IMUConstants::INTERVAL_MS)
    }, true
  ),
  new Command("Chassis/Motor/periodicCmd",
    []() {
      left_encoder->init();
      right_encoder->init();
      left_controller.init();
      right_controller.init();

      SensorRegistry::register_left_encoder(left_encoder);
      SensorRegistry::register_right_encoder(right_encoder);
      SensorRegistry::initialize_heading_filter();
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
      SensorRegistry::update_filtered_heading();
      heading_pid_rad.update(SensorRegistry::get_filtered_heading());
    },
    []() {return false;},
    NULL
  ),

  }
);

static Command* teleop_duty_cmd = new Command("Motor_Encoder/Teleop",
  NULL,
  []() {

    float x = RobotState::get_robot_x() * MotorConstants::MOTOR_TURN_MULTIPLIER;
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
    heading_pid_rad.set_setpoint(SensorRegistry::get_filtered_heading(), ChassisConstants::PIDF_HEADING_TOLERANCE);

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
    float x = RobotState::get_robot_x() * MotorConstants::MOTOR_TURN_MULTIPLIER;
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
    heading_pid_rad.set_setpoint(SensorRegistry::get_filtered_heading(), ChassisConstants::PIDF_HEADING_TOLERANCE);
  },
  []() {return false;},
  [](bool _) {
    left_controller.cancel();
    right_controller.cancel();
    left_teleop_rate_limiter.reset();
    right_teleop_rate_limiter.reset();
  });

static InstantCommand* disable_cmd = new InstantCommand("Motor_Encoder/Disable",
  []() {
    left_controller.cancel();
    right_controller.cancel();
    left_pid_deg_s.set_setpoint(0);
    right_pid_deg_s.set_setpoint(0);
    left_pid_deg_s.reset_sum();
    right_pid_deg_s.reset_sum();
    left_teleop_rate_limiter.reset();
    right_teleop_rate_limiter.reset();
  }
);

static Command* test_rot_cmd = new SequentialCommandGroup(
  {
    AutoBuilder::build_turn_to_deg(0, false),
    // new WaitCommand(500),
    // AutoBuilder::build_turn_to_deg(90, false),
    // new WaitCommand(500),
    // AutoBuilder::build_turn_to_deg(180, false),
    // new WaitCommand(500),
    // AutoBuilder::build_turn_to_deg(270, false),
    // new WaitCommand(500),
    // AutoBuilder::build_turn_to_deg(360, false),
    // new WaitCommand(500),
    // AutoBuilder::build_turn_to_deg(0, false),
    disable_cmd
  }
);

static Command* test_m_cmd = new SequentialCommandGroup(
  {
  AutoBuilder::build_move_m(1),
  new WaitCommand(500),
  AutoBuilder::build_move_m(-1),
  disable_cmd
  }
);

static PrintCommand* no_cmd = new PrintCommand("No Configured Command.");

Command* ChassisBuilder::build_idle() {
  // return disable_cmd;
  return new SequentialCommandGroup({
    test_rot_cmd,
    AutoBuilder::build_move_m(0.5),
    disable_cmd
    });
}

Command* ChassisBuilder::build_periodic() {
  return periodic_cmd;
}
Command* ChassisBuilder::build_teleop() {
  return teleop_pid_cmd;
}

Command* ChassisBuilder::build_disabled() {
  return disable_cmd;
}

Command* auto_cmd = new SequentialCommandGroup("Chassis/Auto", {
  AutoBuilder::build_move_m(2.83 + 0.45),
  AutoBuilder::build_turn_to_deg(-90, false),
  AutoBuilder::build_move_m(1.97),
  AutoBuilder::build_turn_to_deg(0, false),
  AutoBuilder::build_move_m(5.5 + 0.45 + 0.45),
  AutoBuilder::build_turn_to_deg(90, false),
  AutoBuilder::build_move_m(1.72),
  AutoBuilder::build_turn_to_deg(0, false),
  AutoBuilder::build_move_m(0.79 + 0.45 + 0.45),
  AutoBuilder::build_turn_to_deg(-90, false),
  AutoBuilder::build_move_m(3.57 + 0.45),
  AutoBuilder::build_turn_to_deg(-180, false),
  AutoBuilder::build_move_m(6.14 - 0.45 - 0.45),
  disable_cmd
  }, false
);

Command* ChassisBuilder::build_auto() {
  return auto_cmd;
}