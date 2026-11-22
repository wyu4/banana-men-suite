#include "Commands.h"
#include "Constants.h"
#include <Logger.h>

using namespace Constants;
using namespace Commands;

void cleanup_command(Command* command, bool interrupted)
{
  if (!command || !command->scheduled)
    return;

  command->scheduled = false;
  if (command->cleanup)
    command->cleanup(interrupted);
}

void CommandScheduler::activate()
{
  if (!this->useable)
  {
    Logger.println("Command Scheduler's activate() is uncallable.");
    return;
  }

  this->active = true;
}

void CommandScheduler::deactivate()
{
  if (!this->useable)
  {
    Logger.println("Command Scheduler's deactivate() is uncallable.");
    return;
  }

  if (!this->active)
    return;

  this->active = false;

  this->useable = false;
  this->clearing = true;
  for (size_t i = 0; i < CommandConstants::SCHEDULE_CAPACITY; i++)
  {
    Command* cmd = this->buffer[i];
    this->buffer[i] = nullptr;
    cleanup_command(cmd, true);
  }
  this->clearing = false;
  this->useable = true;
}

void CommandScheduler::schedule(Command* command)
{
  if (!command)
    return;

  if (this->clearing)
  {
    Logger.printf("Could not schedule command \"%s\", scheduler is deactivating.\n", command->alias);
    return;
  }

  if (command->scheduled)
  {
    Logger.printf("Command \"%s\" is already scheduled.\n", command->alias);
    return;
  }

  command->scheduler = this;

  const bool was_useable = this->useable;

  // Iterate through buffer
  // Insert *command into the first empty space found
  for (size_t i = 0; i < CommandConstants::SCHEDULE_CAPACITY; i++)
  {
    if (this->buffer[i] == nullptr)
    {
      this->buffer[i] = command;
      command->scheduled = true;
      this->useable = false;
      if (command->initialize)
        command->initialize();
      this->useable = was_useable;
      // Logger.printf("Scheduled command \"%s\" in position %zu.\n", command->alias, i);
      break;
    }
  }

  if (!command->scheduled)
    Logger.printf("Could not schedule command \"%s\", no free position was found.\n", command->alias);
}

void CommandScheduler::unschedule(Command* command)
{
  // if (!this->useable)
  // {
  //   Logger.println("Command Scheduler's unschedule(...) is uncallable.");
  //   return;
  // }

  if (!command)
    return;

  if (!command->scheduled)
    return;

  // Iterate through buffer
  // If current address is same as *command, remove it from the buffer
  for (size_t i = 0; i < CommandConstants::SCHEDULE_CAPACITY; i++)
  {
    if (this->buffer[i] == command)
    {
      this->buffer[i] = nullptr;
      break;
    }
  }

  // Remove before cleanup so cleanup can safely reschedule the command
  const bool was_useable = this->useable;
  this->useable = false;
  cleanup_command(command, true);
  command->scheduler = nullptr;
  this->useable = was_useable;
}

void CommandScheduler::unschedule_all() {
  const bool was_useable = this->useable;
  const bool was_clearing = this->clearing;
  this->useable = false;
  this->clearing = true;

  for (size_t i = 0; i < CommandConstants::SCHEDULE_CAPACITY; i++) {
    Command* cmd = this->buffer[i];
    if (!cmd) continue;
    this->buffer[i] = nullptr;
    cleanup_command(cmd, true);
    if (!cmd->scheduled) cmd->scheduler = nullptr;
  }

  this->clearing = was_clearing;
  this->useable = was_useable;
}

void CommandScheduler::loop()
{
  if (!this->useable)
  {
    Logger.println("Command Scheduler's loop(...) is uncallable.");
    return;
  }

  if (!this->active)
    return;

  this->useable = false;

  for (size_t i = 0; i < CommandConstants::SCHEDULE_CAPACITY; i++)
  {
    Command* cmd = this->buffer[i];
    if (!cmd)
    {
      continue;
    }

    if (cmd->execute)
      cmd->execute();

    if (cmd->is_finished && cmd->is_finished())
    {
      cleanup_command(cmd, false);
      this->buffer[i] = nullptr;
    }
  }
  this->useable = true;
}

size_t CommandScheduler::get_byte_size()
{
  return CommandConstants::SCHEDULE_CAPACITY * (size_t)sizeof(Command*);
}

static CommandScheduler default_scheduler;
CommandScheduler* CommandScheduler::get_default() {
  return &default_scheduler;
}