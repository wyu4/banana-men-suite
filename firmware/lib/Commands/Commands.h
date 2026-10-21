#pragma once
#include <Arduino.h>
#include <functional>

namespace Commands
{
  using cmd_init_t = std::function<void()>;
  using cmd_exec_t = std::function<void()>;
  using cmd_is_fini_t = std::function<bool()>;
  using cmd_clean_t = std::function<void()>;

  struct CommandScheduler;

  struct Command
  {
    Command(cmd_init_t init, cmd_exec_t exec, cmd_is_fini_t is_fini, cmd_clean_t clean);
    Command(const char *alias, cmd_init_t init, cmd_exec_t exec, cmd_is_fini_t is_fini, cmd_clean_t clean);
    const char *alias;
    bool scheduled = false;

    const cmd_init_t initialize;
    const cmd_exec_t execute;
    const cmd_is_fini_t is_finished;
    const cmd_clean_t cleanup;
  };

  struct CommandScheduler
  {
    CommandScheduler();
    void schedule(Command *command);
    void unschedule(Command *command);
    int activate();
    void deactivate();
    void loop();

  private:
    Command **buffer = nullptr;
  };

}