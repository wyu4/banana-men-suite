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
    CommandScheduler *scheduler = nullptr;

    const cmd_init_t initialize;     // Runs once upon command schedule
    const cmd_exec_t execute;        // Runs once per loop call
    const cmd_is_fini_t is_finished; // Returns true whenever the command should be cleaned up and unscheduled
    const cmd_clean_t cleanup;       // Cleans up the command's dependencies. Takes one boolean argument flagging if the command was interrupted.

    // Subclasses capture `this` in their lambdas, so copies would point at the original
    Command(const Command &) = delete;
    Command &operator=(const Command &) = delete;
  };

  using cmd_group_t = Command * [Constants::CommandConstants::GROUP_CAPACITY];

  struct InstantCommand : Command
  {
    InstantCommand(cmd_exec_t cmd_exec);
    InstantCommand(const char *alias, cmd_exec_t cmd_exec);
  };

  struct PrintCommand : InstantCommand
  {
    PrintCommand(const char *statement);
    PrintCommand(std::function<const char *()> statement_supplier);
  };

  struct WaitCommand : Command
  {
    WaitCommand(const unsigned long ms);
    unsigned long init_time;
  };

  struct SequentialCommandGroup : Command
  {
    SequentialCommandGroup(const char *alias, const cmd_group_t &commands);
    SequentialCommandGroup(const cmd_group_t &commands);

  private:
    cmd_group_t commands = {};
    size_t size = 0;
    size_t index = 0;
    bool child_running = false; // True while commands[index] has been scheduled by this group
  };

  struct ParallelCommandGroup : Command
  {
    ParallelCommandGroup(const char *alias, const cmd_group_t &commands, bool race);
    ParallelCommandGroup(const char *alias, const cmd_group_t &commands);
    ParallelCommandGroup(const cmd_group_t &commands, bool race);
    ParallelCommandGroup(const cmd_group_t &commands);
  private:
    cmd_group_t commands = {};
    size_t size = 0;
    size_t commands_finished = 0;
    const bool race = false;
    bool children_scheduled = false;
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
    bool clearing = false; // True while deactivate() is clearing the buffer
  };

}