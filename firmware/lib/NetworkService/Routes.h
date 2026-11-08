#pragma once
#include <esp_http_server.h>

namespace Routes
{
  int registerAll(httpd_handle_t* server_handle, httpd_handle_t* stream_handle);
}

namespace SocketHandler {
  void send_message(const char* str);
}