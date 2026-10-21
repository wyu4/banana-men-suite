#include "Commands.h"
#include "Constants.h"

using namespace Constants;
using namespace Commands;

constexpr size_t BYTE_CAPACITY = CommandConstants::SCHEDULE_CAPACITY * sizeof(Command *);

CommandScheduler::CommandScheduler()
{
}

int CommandScheduler::activate()
{
  if (this->buffer)
  {
    Serial.println("Command Scheduler's buffer was already activated.");
    return 1;
  }

  this->buffer = (Command **)malloc(BYTE_CAPACITY);

  if (this->buffer == NULL)
  {
    Serial.printf("Could not allocate %zu bytes of heap space for Command Scheduler's buffer. %u bytes of heap is remaining.\n",
                  BYTE_CAPACITY,
                  ESP.getFreeHeap());
    return 1;
  }

  memset(this->buffer, 0, BYTE_CAPACITY); // Cleaning the buffer
  Serial.printf("Allocated %zu bytes of heap space for the Command Scheduler's buffer.\n", BYTE_CAPACITY);

  return 0;
}

void CommandScheduler::deactivate()
{
  if (!this->buffer)
    return;

  Command *buffer_copy[CommandConstants::SCHEDULE_CAPACITY];
  memcpy(buffer_copy, this->buffer, BYTE_CAPACITY);

  free(this->buffer);
  this->buffer = nullptr;

  for (size_t i = 0; i < CommandConstants::SCHEDULE_CAPACITY; i++)
  {
    Command *cmd = buffer_copy[i];
    if (cmd)
    {
      cmd->scheduled = false;
      if (cmd->cleanup)
        cmd->cleanup();
    }
  }
}

void CommandScheduler::schedule(Command *command)
{
  if (command->scheduled)
  {
    Serial.printf("Command \"%s\" is already scheduled.\n", command->alias);
    return;
  }

  if (!this->buffer)
  {
    Serial.println("The Command Scheduler is currently deactivated.");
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
      if (command->initialize)
        command->initialize();
      Serial.printf("Scheduled command \"%s\" in position %zu.\n", command->alias, i);
      return;
    }
  }

  Serial.printf("Could not schedule command \"%s\", no free position was found.\n", command->alias);
}

void CommandScheduler::unschedule(Command *command)
{
  if (!this->buffer || !command->scheduled)
    return;

  command->scheduled = false;
  if (command->cleanup)
    command->cleanup();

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
}

void CommandScheduler::loop()
{
  if (!this->buffer)
  {
    Serial.println("Command Scheduler loop() was called while the buffer was not initialized.");
    return;
  }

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
      this->unschedule(cmd);
  }
}