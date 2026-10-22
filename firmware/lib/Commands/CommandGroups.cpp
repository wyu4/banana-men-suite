#include "Commands.h"

using namespace Constants;
using namespace Commands;

SequentialCommandGroup::SequentialCommandGroup(
    const char *alias,
    const cmd_group_t &commands) : Command(alias, [this]()
                                           { this->index = 0; this->child_running = false; }, [this]()
                                           {
                                            if (this->child_running && !this->commands[this->index]->scheduled) {
                                              this->child_running = false;
                                              this->index += 1;
                                            }

                                            if (!this->child_running && this->index < this->size) {
                                              Command *cmd = this->commands[this->index];
                                              this->scheduler->schedule(cmd);
                                              this->child_running = cmd->scheduled;
                                            } }, [this]()
                                           { return this->index >= this->size; }, [this](bool interrupted)
                                           {
                                            if (interrupted && this->child_running && this->index < this->size) {
                                              this->scheduler->unschedule(this->commands[this->index]);
                                            }
                                            this->index = 0;
                                            this->child_running = false; })
{
  while (this->size < CommandConstants::GROUP_CAPACITY && commands[this->size])
  {
    this->commands[this->size] = commands[this->size];
    this->size += 1;
  }
}

SequentialCommandGroup::SequentialCommandGroup(const cmd_group_t &commands) : SequentialCommandGroup("Unnamed SequentialCommandGroup", commands)
{
}
