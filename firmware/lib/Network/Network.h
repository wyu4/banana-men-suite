#pragma once
#include <Arduino.h>

namespace Network
{
  int launch();
  bool is_connected();
  void end();
}