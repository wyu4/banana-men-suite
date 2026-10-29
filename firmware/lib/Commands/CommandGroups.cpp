#include "Commands.h"

using namespace Constants;
using namespace Commands;

SequentialCommandGroup::SequentialCommandGroup(
    const char *alias,
    const cmd_group_t &commands, bool looping) : Command(alias, [this]()
                                                         { this->index = 0; this->child_running = false; }, [this]()
                                                         {
                                            if (this->child_running && !this->commands[this->index]->scheduled) {
                                              this->child_running = false;
                                              this->index += 1;
                                              if (this->looping && this->index >= this->size) {
                                                this->index = 0;
                                              }
                                            }

                                            if (!this->child_running && this->index < this->size) {
                                              Command *cmd = this->commands[this->index];
                                              this->scheduler->schedule(cmd);
                                              this->child_running = cmd->scheduled;
                                            } }, [this]()
                                                         { return !this->looping && this->index >= this->size; }, [this](bool interrupted)
                                                         {
                                            if (interrupted && this->child_running && this->index < this->size) {
                                              this->scheduler->unschedule(this->commands[this->index]);
                                            }
                                            this->index = 0;
                                            this->child_running = false; }),
                                                 looping(looping)
{
  while (this->size < CommandConstants::GROUP_CAPACITY && commands[this->size])
  {
    this->commands[this->size] = commands[this->size];
    this->size += 1;
  }
}

SequentialCommandGroup::SequentialCommandGroup(
    const char *alias,
    const cmd_group_t &commands) : SequentialCommandGroup(alias, commands, false)
{
}

SequentialCommandGroup::SequentialCommandGroup(const cmd_group_t &commands) : SequentialCommandGroup("Unnamed SequentialCommandGroup", commands)
{
}

ParallelCommandGroup::ParallelCommandGroup(
    const char *alias,
    const cmd_group_t &commands,
    bool race) : Command(alias, [this]()
                         { this->commands_finished = 0; this->children_scheduled = false; }, [this]()
                         {
                                            CommandScheduler *scheduler = this->scheduler;
                                            size_t finished = 0;
                                            for (size_t i = 0; i < this->size; i++)
                                            {
                                              Command *cmd = this->commands[i];
                                              if (!this->children_scheduled) 
                                                scheduler->schedule(cmd);
                                              
                                              if (!cmd->scheduled)
                                                finished++;
                                            }
                                            this->children_scheduled = true;
                                            this->commands_finished = finished; }, [this]()
                         {
                                            if (this->race) {
                                              return this->commands_finished > 0 || this->size == 0;
                                            } else {
                                              return this->commands_finished >= this->size;
                                            } }, [this](bool interrupted)
                         {
                                            
                                            if ((this->race || interrupted) && this->children_scheduled && this->commands_finished < this->size) {
                                              for (size_t i = 0; i < this->size; i++)
                                              {
                                                Command *cmd = this->commands[i];
                                                if (cmd->scheduled) this->scheduler->unschedule(cmd);
                                              }
                                            }
                                            this->children_scheduled = false;
                                            this->commands_finished = 0; }),
                 race(race)
{
  while (this->size < CommandConstants::GROUP_CAPACITY && commands[this->size])
  {
    this->commands[this->size] = commands[this->size];
    this->size += 1;
  }
}

ParallelCommandGroup::ParallelCommandGroup(const char *alias, const cmd_group_t &commands) : ParallelCommandGroup(alias, commands, false) {}

ParallelCommandGroup::ParallelCommandGroup(const cmd_group_t &commands, bool race) : ParallelCommandGroup("Unnamed ParallelCommandGroup", commands, race) {}

ParallelCommandGroup::ParallelCommandGroup(const cmd_group_t &commands) : ParallelCommandGroup("Unnamed ParallelCommandGroup", commands, false) {}