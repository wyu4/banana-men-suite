#pragma once
#include <Arduino.h>
#include <functional>
#include "Constants.h"

/**
 * The namespace that governs the main Command and CommandScheduler datatypes.
 */
namespace Commands
{
  using cmd_init_t = std::function<void()>;
  using cmd_exec_t = std::function<void()>;
  using cmd_is_fini_t = std::function<bool()>;
  using cmd_clean_t = std::function<void(bool)>;

  struct CommandScheduler;

  struct Command
  {
    Command(cmd_init_t init, cmd_exec_t exec, cmd_is_fini_t is_fini, cmd_clean_t clean);
    Command(const char *alias, cmd_init_t init, cmd_exec_t exec, cmd_is_fini_t is_fini, cmd_clean_t clean);
    const char *alias;
    bool scheduled = false;

    const cmd_init_t initialize;     // Runs once upon command schedule
    const cmd_exec_t execute;        // Runs once per loop call
    const cmd_is_fini_t is_finished; // Returns true whenever the command should be cleaned up and unscheduled
    const cmd_clean_t cleanup;       // Cleans up the command's dependencies. Takes one boolean argument flagging if the command was interrupted.
  };

  struct CommandScheduler
  {
    void schedule(Command *command);
    void unschedule(Command *command);
    void activate();
    void deactivate();
    void loop();

  private:
    Command *buffer[Constants::CommandConstants::SCHEDULE_CAPACITY] = {};
    bool active = false;
    bool useable = true;
  };

}