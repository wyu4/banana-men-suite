#pragma once

#include "Constants.h"
#include <Arduino.h>

class TimestampLogger : public Print
{
public:
  TimestampLogger();
  size_t write(uint8_t c);
  size_t write(const uint8_t* buffer, size_t size);

private:
  void emit_line(const char* line, size_t len);
  SemaphoreHandle_t mutex_handle;
  StaticSemaphore_t mutex_store;
};

extern TimestampLogger Logger;