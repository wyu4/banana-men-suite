#pragma once
#include "Constants.h"

/**
 * The namespace that governs Commands and the Command Scheduler.
 * Inspired by FRC's command-based programming framework.
 */
namespace Commands
{
  using cmd_init_t = std::function<void()>;
  using cmd_exec_t = std::function<void()>;
  using cmd_is_fini_t = std::function<bool()>;
  using cmd_clean_t = std::function<void(bool)>;

  namespace RobotPhase {
    using cmd_init_t = std::function<void()>;

    enum class Phase {
      IDLE, AUTO, TELEOP, NONE
    };

    Phase get_robot_phase();
    bool get_robot_enabled();
    void set_robot_phase(Phase new_phase);
    void set_robot_enabled(bool new_enabled);
    int8_t get_robot_x();
    int8_t get_robot_y();
    void set_robot_xy(int8_t x, int8_t y);
  };

  struct CommandScheduler;

  /**
   * A base command that a CommandScheduler runs while it is scheduled.
   */
  struct Command
  {
    Command(cmd_init_t init, cmd_exec_t exec, cmd_is_fini_t is_fini, cmd_clean_t clean);
    Command(const char* alias, cmd_init_t init, cmd_exec_t exec, cmd_is_fini_t is_fini, cmd_clean_t clean);
    const char* alias;
    bool scheduled = false;
    CommandScheduler* scheduler = nullptr;

    const cmd_init_t initialize;     // Runs once upon command schedule
    const cmd_exec_t execute;        // Runs once per loop call
    const cmd_is_fini_t is_finished; // Returns true whenever the command should be cleaned up and unscheduled
    const cmd_clean_t cleanup;       // Cleans up the command's dependencies. Takes one boolean argument flagging if the command was interrupted.

    // Subclasses capture `this` in their lambdas, so copies would point at the original
    Command(const Command&) = delete;
    Command& operator=(const Command&) = delete;
  };

  using cmd_group_t = Command * [Constants::CommandConstants::GROUP_CAPACITY];

  /**
   * A command that runs its execute callback once and then finishes.
   */
  struct InstantCommand : Command
  {
    InstantCommand(cmd_exec_t cmd_exec);
    InstantCommand(const char* alias, cmd_exec_t cmd_exec);
  };

  /**
   * An InstantCommand that prints a fixed or supplied statement to Logger.
   */
  struct PrintCommand : InstantCommand
  {
    PrintCommand(const char* statement);
    PrintCommand(std::function<const char* ()> statement_supplier);
  };

  /**
   * A command that finishes once the given number of milliseconds has passed since it was scheduled.
   */
  struct WaitCommand : Command
  {
    WaitCommand(const unsigned long ms);
    unsigned long init_time;
  };

  /**
   * A command that finishes once the given number of milliseconds has passed since it was scheduled.
   */
  struct WaitCommandMicros : Command
  {
    WaitCommandMicros(const unsigned long micros);
    unsigned long init_time;
  };

  /**
   * A command that runs its children one after another, finishing when the last child finishes.
   */
  struct SequentialCommandGroup : Command
  {
    SequentialCommandGroup(const char* alias, const cmd_group_t& commands, bool looping);
    SequentialCommandGroup(const char* alias, const cmd_group_t& commands);
    SequentialCommandGroup(const cmd_group_t& commands, bool looping);
    SequentialCommandGroup(const cmd_group_t& commands);

    const bool looping;

  private:
    cmd_group_t commands = {};
    size_t size = 0;
    size_t index = 0;
    bool child_running = false; // True while commands[index] has been scheduled by this group
  };

  /**
   * A command that runs its children at once, finishing when all of them finish, or when any one finishes if `race` is set.
   */
  struct ParallelCommandGroup : Command
  {
    ParallelCommandGroup(const char* alias, const cmd_group_t& commands, bool race);
    ParallelCommandGroup(const char* alias, const cmd_group_t& commands);
    ParallelCommandGroup(const cmd_group_t& commands, bool race);
    ParallelCommandGroup(const cmd_group_t& commands);

  private:
    cmd_group_t commands = {};
    size_t size = 0;
    size_t commands_finished = 0;
    const bool race = false;
    bool children_scheduled = false;
  };

  /**
   * Manages the lifecycle and execution of commands.
   */
  struct CommandScheduler
  {
    static CommandScheduler* get_default();
    void schedule(Command* command);
    void unschedule(Command* command);
    void unschedule_all();
    void activate();
    void deactivate();
    void loop();
    size_t get_byte_size();

  private:
    Command* buffer[Constants::CommandConstants::SCHEDULE_CAPACITY] = {};
    bool active = false;
    bool useable = true;
    bool clearing = false; // True while deactivate() is clearing the buffer
  };

}