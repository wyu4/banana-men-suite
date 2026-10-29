#include "Commands.h"
#include "Constants.h"

using namespace Constants;
using namespace Commands;

Command::Command(const char *alias, cmd_init_t init, cmd_exec_t exec, cmd_is_fini_t is_fini, cmd_clean_t clean) : alias(alias),
                                                                                                                  initialize(init),
                                                                                                                  execute(exec),
                                                                                                                  is_finished(is_fini),
                                                                                                                  cleanup(clean)
{
}

Command::Command(cmd_init_t init, cmd_exec_t exec, cmd_is_fini_t is_fini, cmd_clean_t clean) : alias(CommandConstants::DEFAULT_CMD_ALIAS),
                                                                                               initialize(init),
                                                                                               execute(exec),
                                                                                               is_finished(is_fini),
                                                                                               cleanup(clean)
{
}

WaitCommand::WaitCommand(const unsigned long ms) : Command("Wait Command", [this]()
                                                           { this->init_time = millis(); }, NULL, [this, ms]()
                                                           { return millis() - this->init_time >= ms; }, NULL),
                                                   init_time(0) {}

WaitCommandMicros::WaitCommandMicros(const unsigned long mc) : Command("Wait Command (micros)", [this]()
                                                                       { this->init_time = micros(); }, NULL, [this, mc]()
                                                                       { return micros() - this->init_time >= mc; }, NULL),
                                                               init_time(0) {}