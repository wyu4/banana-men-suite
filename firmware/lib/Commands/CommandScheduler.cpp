#include "Commands.h"
#include "Constants.h"

using namespace Constants;
using namespace Commands;

void cleanup_command(Command *command, bool interrupted)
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
    Serial.println("Command Scheduler's activate() is uncallable.");
    return;
  }

  this->active = true;
}

void CommandScheduler::deactivate()
{
  if (!this->useable)
  {
    Serial.println("Command Scheduler's deactivate() is uncallable.");
    return;
  }

  if (!this->active)
    return;

  this->active = false;

  this->useable = false;
  for (size_t i = 0; i < CommandConstants::SCHEDULE_CAPACITY; i++)
  {
    cleanup_command(this->buffer[i], true);
    this->buffer[i] = nullptr;
  }
  this->useable = true;
}

void CommandScheduler::schedule(Command *command)
{
  if (!this->useable)
  {
    Serial.println("Command Scheduler's schedule(...) is uncallable.");
    return;
  }

  if (!command)
    return;

  if (command->scheduled)
  {
    Serial.printf("Command \"%s\" is already scheduled.\n", command->alias);
    return;
  }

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
      this->useable = true;
      Serial.printf("Scheduled command \"%s\" in position %zu.\n", command->alias, i);
      break;
    }
  }

  if (!command->scheduled)
    Serial.printf("Could not schedule command \"%s\", no free position was found.\n", command->alias);
}

void CommandScheduler::unschedule(Command *command)
{
  if (!this->useable)
  {
    Serial.println("Command Scheduler's unschedule(...) is uncallable.");
    return;
  }

  if (!command)
    return;

  if (!command->scheduled)
    return;

  this->useable = false;
  cleanup_command(command, true);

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

  this->useable = true;
}

void CommandScheduler::loop()
{
  if (!this->useable)
  {
    Serial.println("Command Scheduler's loop(...) is uncallable.");
    return;
  }

  if (!this->active)
    return;

  this->useable = false;

  for (size_t i = 0; i < CommandConstants::SCHEDULE_CAPACITY; i++)
  {
    Command *cmd = this->buffer[i];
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