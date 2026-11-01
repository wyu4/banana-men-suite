#pragma once

#include <Arduino.h>

class TimestampLogger : public Print
{
public:
  size_t write(uint8_t c);
  size_t write(const uint8_t* buffer, size_t size);

private:
  bool at_line_start = true;
};

extern TimestampLogger Logger;