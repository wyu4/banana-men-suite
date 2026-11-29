#include "CommandBuilders.h"
#include "Commands.h"
#include "Routes.h"

using namespace Constants;
using namespace Commands;

#define LED_PIN Constants::PinConstants::STATUS_LIGHT_PIN

static InstantCommand* high_cmd = new InstantCommand("StatusLight/High",
  []() {
    analogWrite(LED_PIN, 255);
  }
);

static InstantCommand* low_cmd = new InstantCommand("StatusLight/High",
  []() {
    analogWrite(LED_PIN, 0);
  }
);

static WaitCommand* pulse_time = new WaitCommand(250);


static SequentialCommandGroup* disable_cmd = new SequentialCommandGroup("StatusLight/Disable", {
  new InstantCommand(
  []() {
    static int fade_counter = 0;
    static bool fade_in = true;

    if (SocketHandler::get_is_connected()) {
      fade_counter = 0;
      fade_in = true;
      analogWrite(LED_PIN, 255);
      return;
    }

    if (fade_in) {
      fade_counter += 1;
    }
    else {
      fade_counter -= 1;
    }
    fade_counter = constrain(fade_counter, 0, 255);

    if (fade_counter >= 255) {
      fade_in = false;
    }
    else if (fade_counter <= 0) {
      fade_in = true;
    }
    analogWrite(LED_PIN, fade_counter);
  }),
  new WaitCommand(2),
  }, true);

static SequentialCommandGroup* pulse_cmd = new SequentialCommandGroup("StatusLight/Pulse",
  {
    high_cmd,
    pulse_time,
    low_cmd,
    pulse_time,
  }, true
  );

SequentialCommandGroup* StatusLightBuilder::build_enabled() {
  return pulse_cmd;
}

SequentialCommandGroup* StatusLightBuilder::build_disabled() {
  return disable_cmd;
}

#undef LED_PIN