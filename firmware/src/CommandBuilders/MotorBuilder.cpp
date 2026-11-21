#include "CommandBuilders.h"
#include "Sensor.h"
#include "Constants.h"
#include "Logger.h"

using namespace Sensor;
using namespace Constants;

static Sensor::QuadratureEncoder left_encoder(PinConstants::Motor::ENCODER_LEFT_A, PinConstants::Motor::ENCODER_LEFT_B);
static Sensor::QuadratureEncoder right_encoder(PinConstants::Motor::ENCODER_RIGHT_A, PinConstants::Motor::ENCODER_RIGHT_B);

static Command* periodic_cmd = new Command("Encoder/periodicCmd",
  []() {
    left_encoder.init();
    right_encoder.init();
  },
  []() {
    left_encoder.update();
    right_encoder.update();
  },
  []() {return false;}, NULL);

static SequentialCommandGroup* log_test_cmd = new SequentialCommandGroup("Encoder/logTestCmd", {
    new InstantCommand([]() {
      Logger.printf("Left/Right Degrees: [%.2f][%.2f]\n", left_encoder.read_deg(), right_encoder.read_deg());
    }),
    new WaitCommand(100)
  }, true);

Command* MotorBuilder::build_periodic() {
  return periodic_cmd;
}

SequentialCommandGroup* MotorBuilder::build_log_test() {
  return log_test_cmd;
}