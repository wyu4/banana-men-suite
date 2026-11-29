#include "Routes.h"
#include <Arduino.h>
#include "Sensor.h"
#include "Constants.h"
#include "BuildMetadata.h"
#include <lwip/sockets.h>
#include <esp_ota_ops.h>
#include <Logger.h>
#include "Commands.h"
#include <atomic>

#define JPEG_PART_BOUNDARY "123456789000000000000987654321"

using namespace Constants;
using namespace Commands::RobotState;

int get_signal_strength()
{
  wifi_sta_list_t sta_list;
  esp_wifi_ap_get_sta_list(&sta_list);

  int8_t strength = 0;

  if (sta_list.num > 0)
  {
    strength = sta_list.sta[0].rssi;
  }

  return strength;
}

bool handle_cors(httpd_req_t* req)
{
  char request_origin[64] = { 0 };

  const esp_err_t res = httpd_req_get_hdr_value_str(req, "Origin", request_origin, sizeof(request_origin));
  if (res == ESP_ERR_NOT_FOUND)
  {
    return true;
  }
  if (res != ESP_OK)
  {
    Logger.printf("API access rejected due to inability to read origin (%s).\n", esp_err_to_name(res));
    httpd_resp_send_500(req);
    return false;
  }

  for (const char* origin : NetworkConstants::ALLOWED_ORIGINS)
  {
    if (strcmp(request_origin, origin) != 0)
      continue;

    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", origin);
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    // Logger.printf("API access granted to [%s].\n", request_origin);

    return true;
  }

  Logger.printf("API access rejected for [%s].\n", request_origin);
  httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Your origin was rejected by CORS policy.");
  return false;
}

namespace SocketHandler {
  static httpd_handle_t ws_server = NULL;

  struct async_response_ctx {
    httpd_handle_t handle;
    int descriptor;
  };

  struct async_response_msg {
    async_response_ctx* context;
    char* message;
    async_response_msg(async_response_ctx* context, char* message) : context(context), message(message) {

    }
  };

  static TaskHandle_t broadcast_task = NULL;
  static TaskHandle_t ping_check_task = NULL;
  static std::atomic<int> ws_file_desc{ -1 };
  static std::atomic<unsigned long> last_ping_recv{ 0 };
  static std::atomic<unsigned long> ws_opened_ms{ 0 };

  enum class CommandAge { FRESH, STALE, EXPIRED };

  // Rate-limited so a stream of late 20Hz 'xy' packets doesn't flood the console.
  static void log_late_command(const char* tag, long age_ms, const char* action) {
    static unsigned long last_log_ms = 0;
    static unsigned suppressed = 0;
    unsigned long now = millis();
    if (last_log_ms != 0 && now - last_log_ms < 1000) {
      suppressed++;
      return;
    }
    Logger.printf("Websocket '%s' command is %ldms old; %s (%u similar suppressed).\n", tag, age_ms, action, suppressed);
    last_log_ms = now;
    suppressed = 0;
  }

  // Compares the client's board-clock timestamp against millis(). Unparseable timestamps and
  // ones too far in the future (stale clock sync, e.g. across a board reboot) count as EXPIRED.
  static CommandAge check_command_age(const char* raw_ts, long* age_out) {
    char* end = nullptr;
    unsigned long ts = strtoul(raw_ts, &end, 10);
    if (end == raw_ts || *end != '\0') {
      *age_out = -1;
      return CommandAge::EXPIRED;
    }

    // Signed difference so the comparison survives millis() wrapping.
    long age = (long)(int32_t)(uint32_t)(millis() - ts);
    *age_out = age;

    if (age < -NetworkConstants::SOCKET_CMD_FUTURE_TOLERANCE_MS) return CommandAge::EXPIRED;
    if (age > NetworkConstants::SOCKET_CMD_DISABLE_LATENCY_MS) return CommandAge::EXPIRED;
    if (age > NetworkConstants::SOCKET_CMD_IGNORE_LATENCY_MS) return CommandAge::STALE;
    return CommandAge::FRESH;
  }

  // Tells the client the board disabled itself, so its UI drops out of "Enabled".
  // Format: disable;<reason>
  static void echo_force_disable(const char* reason) {
    char body[96];
    snprintf(body, sizeof(body), "disable;%s", reason);
    send_message(body);
  }

  static void disable_for_latency(const char* tag, long age_ms) {
    set_robot_xy(0, 0);
    // Echo even if already disabled, in case the client thinks it's enabled (e.g. a late enable).
    bool was_enabled = get_robot_enabled();
    set_robot_enabled(false);
    char reason[64];
    snprintf(reason, sizeof(reason), "'%s' command %ldms old", tag, age_ms);
    echo_force_disable(reason);
    if (was_enabled) {
      Logger.printf("Websocket '%s' command is %ldms old (limit %ldms). Robot disabled.\n",
        tag, age_ms, NetworkConstants::SOCKET_CMD_DISABLE_LATENCY_MS);
    }
  }

  static void handle_websocket_receives(uint8_t** payload, size_t length) {
    char* casted_payload = (char*)*payload;
    char* chunk_buffer[NetworkConstants::SOCKET_RECV_CHUNK_COUNT_CAPACITY] = { nullptr };
    size_t chunk_count = 0;

    chunk_buffer[chunk_count++] = casted_payload;

    // Split the payload
    for (size_t i = 0; i < length; i++) {
      if (casted_payload[i] != ';') {
        continue;
      }
      if (chunk_count >= NetworkConstants::SOCKET_RECV_CHUNK_COUNT_CAPACITY) {
        Logger.printf("Websocket packet [%s] has too many chunks (max set to %u). Excess is truncated.\n", casted_payload, NetworkConstants::SOCKET_RECV_CHUNK_COUNT_CAPACITY);
        break;
      }

      casted_payload[i] = '\0';
      chunk_buffer[chunk_count++] = &casted_payload[i + 1];
    }

    const char* tag = chunk_buffer[0];
    if (strcmp(tag, "robotstate") == 0) {
      // Format: robotstate;<board ms>;<enabled>;<phase>
      if (chunk_count < 4) {
        Logger.printf("Websocket 'robotstate' packet expects 4 chunks, got %u.\n", chunk_count);
        return;
      }
      const bool wants_enabled = strcmp(chunk_buffer[2], "1") == 0;

      // A disable request is always honored, no matter how late it arrives.
      long age;
      CommandAge freshness = check_command_age(chunk_buffer[1], &age);
      if (wants_enabled && freshness == CommandAge::EXPIRED) {
        disable_for_latency(tag, age);
        return;
      }
      if (wants_enabled && freshness == CommandAge::STALE) {
        log_late_command(tag, age, "enable ignored");
        // The client already shows "Enabled"; tell it the enable didn't take.
        if (!get_robot_enabled()) {
          char reason[64];
          snprintf(reason, sizeof(reason), "enable %ldms old, ignored", age);
          echo_force_disable(reason);
        }
        return;
      }

      // Logger.printf("Recv enabled: %s\n", chunk_buffer[2]);
      set_robot_enabled(wants_enabled);
      if (strcmp(chunk_buffer[3], "teleop") == 0) {
        set_robot_phase(Phase::TELEOP);
      }
      else if (strcmp(chunk_buffer[3], "auto") == 0) {
        set_robot_phase(Phase::AUTO);
      }
      else {
        set_robot_phase(Phase::IDLE);
      }
    }
    else if (strcmp(tag, "ping") == 0) {
      last_ping_recv = millis();
    }
    else if (strcmp(tag, "restart") == 0) {
      Logger.println("Microcontroller reboot was requested by client via 'restart' tag.");
      set_robot_xy(0, 0);
      set_robot_enabled(false);
      Serial.flush();
      vTaskDelay(pdMS_TO_TICKS(500));
      ESP.restart();
    }
    else if (strcmp(tag, "xy") == 0) {
      // Format: xy;<board ms>;<x>;<y>
      if (chunk_count < 4) {
        Logger.printf("Websocket 'xy' packet expects 4 chunks, got %u.\n", chunk_count);
        return;
      }

      // Late packets don't refresh last_ping_recv, so a sustained stall still trips the ping timeouts.
      long age;
      CommandAge freshness = check_command_age(chunk_buffer[1], &age);
      if (freshness == CommandAge::EXPIRED) {
        // Only echo when it actually changes state; xy streams at 20Hz.
        if (get_robot_enabled()) disable_for_latency(tag, age);
        else set_robot_xy(0, 0);
        return;
      }
      if (freshness == CommandAge::STALE) {
        log_late_command(tag, age, "ignored");
        return;
      }

      char* raw_x = chunk_buffer[2];
      char* raw_y = chunk_buffer[3];
      int8_t x, y;
      if (strcmp(raw_x, "1") == 0) {
        x = 1;
      }
      else if (strcmp(raw_x, "-1") == 0) {
        x = -1;
      }
      else {
        x = 0;
      }

      if (strcmp(raw_y, "1") == 0) {
        y = 1;
      }
      else if (strcmp(raw_y, "-1") == 0) {
        y = -1;
      }
      else {
        y = 0;
      }

      set_robot_xy(x, y);
      last_ping_recv = millis();
    }
    else {
      Logger.printf("Websocket received unknown tag [%s].\n", tag);
    }
  }

  void async_send_message(void* arg) {
    httpd_ws_frame_t ws_frame;

    struct async_response_msg* msg = (async_response_msg*)arg;
    async_response_ctx* context = msg->context;
    char* body = msg->message;

    memset(&ws_frame, 0, sizeof(httpd_ws_frame_t));
    ws_frame.payload = (uint8_t*)body;
    ws_frame.len = strlen(body);
    ws_frame.type = HTTPD_WS_TYPE_TEXT;

    httpd_ws_send_frame_async(context->handle, context->descriptor, &ws_frame);
    free(body);
    free(context);
    free(msg);
  }

  bool get_is_connected() {
    return ws_file_desc.load() >= 0;
  }

  void send_message(const char* str) {
    int file_descriptor = ws_file_desc.load();
    if (file_descriptor < 0) return;

    char* body = strdup(str);
    if (!body) {
      Serial.println("ERROR WHILE SENDING MESSAGE: NO MEMORY TO CLONE BODY.");
      return;
    }

    struct async_response_msg* msg = (async_response_msg*)malloc(sizeof(async_response_msg));
    struct async_response_ctx* context = (async_response_ctx*)malloc(sizeof(async_response_ctx));
    if (!msg) {
      free(body);
      return;
    };
    if (!context) {
      free(body);
      free(msg);
      return;
    };
    context->handle = ws_server;
    context->descriptor = file_descriptor;

    msg->context = context;
    msg->message = body;

    if (httpd_queue_work(ws_server, async_send_message, msg) != ESP_OK) {
      free(body);
      free(context);
      free(msg);
    };
  }

  static void broadcast_loop(void*) {
    // getSketchSize() runs esp_image_verify (reads + hashes the whole app image),
    // which takes a long time. The image can't change while running, so compute once.
    const uint32_t total_flash = esp_ota_get_running_partition()->size;
    const uint32_t free_flash = total_flash - ESP.getSketchSize();

    TickType_t last_tick = xTaskGetTickCount();
    while (true) {
      vTaskDelayUntil(&last_tick, pdMS_TO_TICKS(NetworkConstants::SOCKET_METADATA_INTERVAL_MS));

      Sensor::QuadratureEncoder* left_enc = SensorRegistry::get_left_encoder();
      Sensor::QuadratureEncoder* right_enc = SensorRegistry::get_right_encoder();

      char body[NetworkConstants::SOCKET_METADATA_CAPACITY];
      snprintf(body, sizeof(body),
        "meta;%lu;%u;%u;%u;%u;%u;%u;%u;%u;%.2f;%.2f;%.2f;%.4f;%.4f;%0.4f;%0.4f;%0.4f;%0.4f\0",
        millis(),
        NetworkConstants::STREAM_PORT,
        (unsigned)NetworkConstants::STREAM_INTERVAL_MS,
        ESP.getFreePsram(),
        ESP.getPsramSize(),
        ESP.getFreeHeap(),
        ESP.getHeapSize(),
        free_flash,
        total_flash,
        temperatureRead(),
        Sensor::Battery::read_voltage(),
        BatteryConstants::MAX_VOLTAGE,
        left_enc != nullptr ? left_enc->read_rotations() * ChassisConstants::DIST_PER_SPROCKET_REV_M : 0.0f,
        right_enc != nullptr ? right_enc->read_rotations() * ChassisConstants::DIST_PER_SPROCKET_REV_M : 0.0f,
        left_enc != nullptr ? left_enc->read_rotations_per_sec() * ChassisConstants::DIST_PER_SPROCKET_REV_M : 0.0f,
        right_enc != nullptr ? right_enc->read_rotations_per_sec() * ChassisConstants::DIST_PER_SPROCKET_REV_M : 0.0f,
        SensorRegistry::imu_is_registered() ? Sensor::IMU::get_yaw_rad_per_s() : 0.0f,
        SensorRegistry::get_filtered_heading()
      );

      send_message(body);
    }
  }

  void close_session(const char* reason) {
    // exchange() so concurrent callers (ping task, WiFi event) only close once.
    int file_descriptor = ws_file_desc.exchange(-1);
    set_robot_xy(0, 0);
    set_robot_enabled(false);
    if (file_descriptor < 0) return;

    Logger.printf("Closing websocket session: %s.\n", reason);
    esp_err_t res = httpd_sess_trigger_close(ws_server, file_descriptor);
    if (res != ESP_OK) {
      Logger.printf("Could not close websocket session (%s).\n", esp_err_to_name(res));
    }
  }

  static void ping_check_loop(void*) {
    TickType_t last_tick = xTaskGetTickCount();
    bool stalled = false;
    while (true) {
      vTaskDelayUntil(&last_tick, pdMS_TO_TICKS(NetworkConstants::SOCKET_PING_CHECK_INT_MS));

      int file_descriptor = ws_file_desc.load();
      if (file_descriptor < 0) continue;

      if (httpd_ws_get_fd_info(ws_server, file_descriptor) != HTTPD_WS_CLIENT_WEBSOCKET) {
        ws_file_desc = -1;
        set_robot_xy(0, 0);
        set_robot_enabled(false);
        // Logger.println("Websocket connection not found.");
        continue;
      }

      // Before the first fresh 'xy', time the connection from when it opened. Otherwise a client
      // that vanishes before syncing its clock would hold the socket (and the status light) forever.
      unsigned long last_ping = last_ping_recv.load();
      const bool has_pinged = last_ping != 0;
      unsigned long dt = millis() - (has_pinged ? last_ping : ws_opened_ms.load());

      if (!has_pinged) {
        stalled = false;
      }
      // Brief stall: stop driving but keep the socket open, so a short WiFi hiccup
      // doesn't force a full reconnect. The next 'xy' packet resumes driving.
      else if (dt > NetworkConstants::SOCKET_PING_STOP_TIMEOUT_MS) {
        if (!stalled) {
          stalled = true;
          set_robot_xy(0, 0);
          Logger.printf("Websocket stalled (%lums since ping). Drive input zeroed.\n", dt);
        }
      }
      else if (stalled) {
        stalled = false;
        Logger.println("Websocket recovered from stall.");
      }

      // Long stall: assume the client is gone
      if (dt > NetworkConstants::SOCKET_PING_CLOSE_TIMEOUT_MS) {
        char reason[64];
        snprintf(reason, sizeof(reason), "%lums without %s", dt, has_pinged ? "a ping" : "a first ping");
        close_session(reason);
        stalled = false;
      }
    }
  }

  void trigger(httpd_handle_t handler) {
    if (broadcast_task || ping_check_task) return;
    last_ping_recv = millis();
    ws_server = handler;
    xTaskCreatePinnedToCore(broadcast_loop, "ws_meta", 4096, nullptr, 5, &broadcast_task, 0);
    xTaskCreatePinnedToCore(ping_check_loop, "ws_ping_chck", 4096, nullptr, 5, &ping_check_task, 0);
  }
}

// ---------------------------------------------------------------------------
// HTTP request handlers
// ---------------------------------------------------------------------------

namespace Handler
{
  static esp_err_t root_metadata_handler(httpd_req_t* req)
  {
    if (!handle_cors(req))
      return ESP_OK;

    uint32_t send_start_ms = millis();
    char build[NetworkConstants::API_METADATA_CAPACITY / 2];
    snprintf(build, sizeof(build),
      "{\"git_branch\":\"%s\",\"git_hash\":\"%s\",\"git_author\":\"%s\",\"git_date\":\"%s\",\"git_message\":\"%s\",\"git_tree\":\"%s\",\"git_changes_are_committed\":%s,\"build_date\":\"%s\",\"changed_files\":%s}",
      BuildMetadata::GIT_BRANCH,
      BuildMetadata::GIT_HASH,
      BuildMetadata::GIT_AUTHOR,
      BuildMetadata::GIT_DATE,
      BuildMetadata::GIT_MESSAGE,
      BuildMetadata::GIT_TREE,
      BuildMetadata::GIT_CHANGES_ARE_COMMITTED ? "true" : "false",
      BuildMetadata::BUILD_DATE,
      BuildMetadata::GIT_UNCOMMITTED);

    const uint32_t total_flash = esp_ota_get_running_partition()->size;
    const uint32_t free_flash = total_flash - ESP.getSketchSize();

    char body[NetworkConstants::API_METADATA_CAPACITY];
    int length = snprintf(body, sizeof(body),
      "{\"serverPort\":%u,\"streamPort\":%u,\"streamIntervalMs\":%u,\"freePSRAM\":%u,\"totalPSRAM\":%u,\"freeHeap\":%u,\"totalHeap\":%u,\"freeFlash\":%u,\"totalFlash\":%u,\"temperatureCelsius\":%.2f,\"build\":%s}",
      NetworkConstants::SERVER_PORT,
      NetworkConstants::STREAM_PORT,
      (unsigned)NetworkConstants::STREAM_INTERVAL_MS,
      ESP.getFreePsram(),
      ESP.getPsramSize(),
      ESP.getFreeHeap(),
      ESP.getHeapSize(),
      free_flash,
      total_flash,
      temperatureRead(),
      build);
    httpd_resp_set_type(req, "application/json");

    const unsigned long send_start = millis();
    httpd_resp_send(req, body, length);
    const unsigned long send_duration = millis() - send_start;
    if (send_duration > NetworkConstants::SLOW_SEND_THRESHOLD_MS)
    {
      Logger.printf("Metadata took longer than expected to send: %u ms at %d dBm\n", send_duration, get_signal_strength());
    }
    return ESP_OK;
  }

  static esp_err_t camera_handler(httpd_req_t* req)
  {
    if (!handle_cors(req))
      return ESP_OK;

    Logger.println("Started camera stream.");
    const char* STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" JPEG_PART_BOUNDARY;
    const char* STREAM_PART = "\r\n--" JPEG_PART_BOUNDARY "\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

    camera_fb_t* borrowed_frame = nullptr;
    esp_err_t response = httpd_resp_set_type(req, STREAM_CONTENT_TYPE);

    if (NetworkConstants::STREAM_NAGLE_ALGORITHM_DISABLED)
    {
      int socket_descriptor = httpd_req_to_sockfd(req);
      int no_delay = 1;
      setsockopt(socket_descriptor, IPPROTO_TCP, TCP_NODELAY, &no_delay, sizeof(no_delay));
    }

    if (response != ESP_OK)
      return response;

    char* send_buffer = (char*)ps_malloc(NetworkConstants::STREAM_SEND_CAPACITY);
    char header_buffer[NetworkConstants::STREAM_HEADER_CAPACITY];

    if (!send_buffer)
    {
      Logger.println("Could not allocate camera stream send buffer.");
      return ESP_ERR_NO_MEM;
    }

    while (true)
    {
      TickType_t frame_start = xTaskGetTickCount();

      // unsigned long borrow_start = micros();
      borrowed_frame = Sensor::Camera::borrow_frame_buffer();
      // Logger.printf("Took %u μs to borrow frame.\n", micros() - borrow_start);
      if (!borrowed_frame)
      {
        httpd_resp_send_500(req);
        response = ESP_FAIL;
        Logger.println("Frame not found.");
        break;
      }

      if (borrowed_frame->format != CameraConstants::FORMAT)
      {
        Logger.println("The web server received a camera frame with an unsupported format.");
      }
      else
      {
        unsigned long send_start_ms = millis();
        size_t header_length = snprintf(header_buffer, sizeof(header_buffer), STREAM_PART, borrowed_frame->len);

        size_t required_space = header_length + borrowed_frame->len;
        if (required_space > NetworkConstants::STREAM_SEND_CAPACITY)
        {
          Logger.printf("Camera frame too large for send buffer: %u bytes out of %u byte capacity.\n", required_space, NetworkConstants::STREAM_SEND_CAPACITY);
        }
        else
        {
          memcpy(send_buffer, header_buffer, header_length);
          memcpy(send_buffer + header_length, borrowed_frame->buf, borrowed_frame->len);
          response = httpd_resp_send_chunk(req, send_buffer, required_space);
        }

        uint32_t send_duration_ms = millis() - send_start_ms;
        if (send_duration_ms > NetworkConstants::SLOW_SEND_THRESHOLD_MS)
        {

          Logger.printf("Camera stream took longer than expected to send: %u ms for %u byte frame (%s) at %d dBm\n",
            (unsigned)send_duration_ms,
            (unsigned)required_space,
            esp_err_to_name(response),
            get_signal_strength());
        }
      }

      Sensor::Camera::return_frame_buffer(borrowed_frame);
      borrowed_frame = nullptr;

      if (response != ESP_OK)
        break;
      vTaskDelayUntil(&frame_start, pdMS_TO_TICKS(NetworkConstants::STREAM_INTERVAL_MS));
    }

    free(send_buffer);

    if (borrowed_frame)
    {
      Sensor::Camera::return_frame_buffer(borrowed_frame);
    }

    Logger.println("Terminated camera stream.");
    return response;
  }

  static esp_err_t websocket_handler(httpd_req_t* req) {
    if (req->method == HTTP_GET) {
      int socket_descriptor = httpd_req_to_sockfd(req);

      if (NetworkConstants::STREAM_NAGLE_ALGORITHM_DISABLED)
      {
        int no_delay = 1;
        setsockopt(socket_descriptor, IPPROTO_TCP, TCP_NODELAY, &no_delay, sizeof(no_delay));
      }

      // Publish the descriptor last so the ping task never sees it with stale timing state.
      SocketHandler::last_ping_recv = 0;
      SocketHandler::ws_opened_ms = millis();
      SocketHandler::ws_file_desc = socket_descriptor;
      Logger.println("New websocket connection opened.");

      return ESP_OK;
    }

    httpd_ws_frame_t ws_frame;
    uint8_t* buffer = NULL;
    memset(&ws_frame, 0, sizeof(httpd_ws_frame_t));
    ws_frame.type = HTTPD_WS_TYPE_TEXT;

    esp_err_t response = httpd_ws_recv_frame(req, &ws_frame, 0);
    if (response != ESP_OK) return response;

    if (ws_frame.len) {
      buffer = (uint8_t*)calloc(1, ws_frame.len + 1);

      if (!buffer) return ESP_ERR_NO_MEM;
      ws_frame.payload = buffer;

      response = httpd_ws_recv_frame(req, &ws_frame, ws_frame.len);
      if (response != ESP_OK) {
        free(buffer);
        return response;
      }

      // Logger.printf("Received websocket packet [%s]\n", ws_frame.payload);
      SocketHandler::handle_websocket_receives(&(ws_frame.payload), ws_frame.len);
    }

    free(buffer);

    return ESP_OK;
  }
}

// static const httpd_uri_t hello_world_uri= {
//     .uri       = "/",               // the address at which the resource can be found
//     .method    = HTTP_GET,          // The HTTP method (HTTP_GET, HTTP_POST, ...)
//     .handler   = hello_get_handler, // The function which process the request
//     .user_ctx  = NULL               // Additional user data for context
// };

static httpd_uri_t uris[1];

static const httpd_uri_t camera_stream_uri = { .uri = "/",
                                              .method = HTTP_GET,
                                              .handler = Handler::camera_handler,
                                              .user_ctx = NULL };

static const httpd_uri_t websocket_uri = {
  .uri = "/socket",
  .method = HTTP_GET,
  .handler = Handler::websocket_handler,
  .user_ctx = NULL,
  .is_websocket = true,
};

// Returns the number of entries in `uris` that were populated.
static size_t build_server_uris()
{
  size_t count = 0;
  uris[count++] = {
      .uri = "/metadata",
      .method = HTTP_GET,
      .handler = Handler::root_metadata_handler,
      .user_ctx = NULL };

  return count;
}

int Routes::registerAll(httpd_handle_t* server_handle, httpd_handle_t* stream_handle)
{
  const size_t uri_count = build_server_uris();

  for (size_t i = 0; i < uri_count; i++)
  {
    const httpd_uri_t& uri = uris[i];
    if (httpd_register_uri_handler(*server_handle, &uri) != ESP_OK)
    {
      Logger.print(F("Could not register URI "));
      Logger.println(uri.uri);
      return 1;
    }
    Logger.printf("Set up server URI %s\n", uri.uri);
  }

  if (httpd_register_uri_handler(*server_handle, &websocket_uri) != ESP_OK)
  {
    Logger.print(F("Could not register websocket URI "));
    Logger.println(websocket_uri.uri);
    return 1;
  }
  Logger.println("Set up websocket URI.");
  SocketHandler::trigger(*server_handle);
  Logger.println("Triggered websocket tasks.");

  if (httpd_register_uri_handler(*stream_handle, &camera_stream_uri) != ESP_OK)
  {
    Logger.print(F("Could not register stream URI "));
    Logger.println(camera_stream_uri.uri);
    return 1;
  }
  Logger.println("Set up camera stream URI.");
  return 0;
}