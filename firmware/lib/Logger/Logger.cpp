#include "Logger.h"

void formatted_millis(char* buffer, size_t len)
{
  const unsigned long ms = millis();
  const unsigned long hours = (ms % 86400000UL) / 3600000UL;
  const unsigned long minutes = (ms % 3600000UL) / 60000UL;
  const unsigned long seconds = (ms % 60000UL) / 1000UL;
  const unsigned long milliseconds = ms % 1000UL;
  snprintf(buffer, len, "%02lu:%02lu:%02lu:%03lu", hours, minutes, seconds, milliseconds);
}

size_t TimestampLogger::write(uint8_t c)
{
  if (at_line_start)
  {
    char msBuffer[24];
    formatted_millis(msBuffer, sizeof(msBuffer));
    Serial.printf("[%s] - ", msBuffer);
    at_line_start = false;
  }
  Serial.write(c);
  if (c == '\n')
  {
    at_line_start = true;
  }
  return 1;
}

size_t TimestampLogger::write(const uint8_t* buffer, size_t size)
{
  for (size_t i = 0; i < size; i++)
  {
    write(buffer[i]);
  }
  return size;
}

TimestampLogger Logger;
