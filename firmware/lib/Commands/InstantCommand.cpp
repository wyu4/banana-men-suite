#include "Commands.h"
#include <functional>

using namespace Commands;

InstantCommand::InstantCommand(cmd_exec_t exec) : Command(Constants::CommandConstants::DEFAULT_INSTANT_CMD_ALIAS, NULL, exec, []()
                                                          { return true; }, NULL)
{
}

InstantCommand::InstantCommand(const char *alias, cmd_exec_t exec) : Command(alias, NULL, exec, []()
                                                                             { return true; }, NULL)
{
}

PrintCommand::PrintCommand(const char *statement) : InstantCommand("Print Command", [statement]()
                                                                   { Serial.println(statement); }) {}

PrintCommand::PrintCommand(std::function<const char *()> statement_supplier) : InstantCommand("Print Command", [statement_supplier]()
                                                                                              { Serial.println(statement_supplier()); }) {}
