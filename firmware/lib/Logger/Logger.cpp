#include <pthread.h>
#include "Logger.h"
#include "Routes.h"
#include "Constants.h"

struct Line {
  char content[Constants::LoggerConstants::LINE_CAPACITY];
  size_t length = 0;
};

static pthread_key_t line_key;
static pthread_once_t line_key_once = PTHREAD_ONCE_INIT;

static void make_line_key() {
  pthread_key_create(&line_key, free);   // buffer freed when the task is deleted
}

static Line* get_line() {
  pthread_once(&line_key_once, make_line_key);
  Line* line = (Line*)pthread_getspecific(line_key);
  if (!line) {
    line = (Line*)calloc(1, sizeof(Line));
    if (line) pthread_setspecific(line_key, line);
  }
  return line;
}

void formatted_millis(char* buffer, size_t len)
{
  const unsigned long ms = millis();
  const unsigned long hours = (ms % 86400000UL) / 3600000UL;
  const unsigned long minutes = (ms % 3600000UL) / 60000UL;
  const unsigned long seconds = (ms % 60000UL) / 1000UL;
  const unsigned long milliseconds = ms % 1000UL;
  snprintf(buffer, len, "%02lu:%02lu:%02lu:%03lu", hours, minutes, seconds, milliseconds);
}

TimestampLogger::TimestampLogger() {
  mutex_handle = xSemaphoreCreateMutexStatic(&mutex_store);
}

void TimestampLogger::emit_line(const char* line, size_t len)
{
  char timestamp[24];
  formatted_millis(timestamp, sizeof(timestamp));

  xSemaphoreTake(mutex_handle, portMAX_DELAY);
  Serial.printf("[%s] - %.*s\n", timestamp, (int)len, line);
  xSemaphoreGive(mutex_handle);

  char ws_buffer[Constants::LoggerConstants::LINE_CAPACITY + 32];
  snprintf(ws_buffer, sizeof(ws_buffer), "msg;%s;%s", timestamp, line);
  SocketHandler::send_message(ws_buffer);
}

size_t TimestampLogger::write(uint8_t c)
{
  Line* buffer = get_line();
  char* content = buffer->content;
  size_t& length = buffer->length;

  if (c == '\n') {
    content[length] = '\0';
    emit_line(content, length);
    length = 0;
  }
  else if (c != '\r' && length < Constants::LoggerConstants::LINE_CAPACITY - 1) {
    content[length] = c;
    length++;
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
