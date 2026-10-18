#include "Routes.h"
#include <Arduino.h>
#include "Sensor.h"
#include "Constants.h"
#include "Frontend.h"
#include "BuildMetadata.h"
#include <lwip/sockets.h>
#include <HTTP_Method.h>

#define PART_BOUNDARY "123456789000000000000987654321"

using namespace Constants;

bool handle_cors(httpd_req_t *req)
{
  char request_origin[64] = {0};

  const esp_err_t res = httpd_req_get_hdr_value_str(req, "Origin", request_origin, sizeof(request_origin));
  if (res == ESP_ERR_NOT_FOUND)
  {
    return true;
  }
  if (res != ESP_OK)
  {
    Serial.printf("API access rejected due to inability to read origin (%s).\n", esp_err_to_name(res));
    httpd_resp_send_500(req);
    return false;
  }

  for (const char *origin : NetworkConstants::ALLOWED_ORIGINS)
  {
    if (strcmp(request_origin, origin) != 0)
      continue;

    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", origin);
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    // Serial.printf("API access granted to [%s].\n", request_origin);

    return true;
  }

  Serial.printf("API access rejected for [%s].\n", request_origin);
  httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Your origin was rejected by CORS policy.");
  return false;
}

namespace Handler
{
  static esp_err_t root_handler(httpd_req_t *req)
  {
    if (!handle_cors(req))
      return ESP_OK;

    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_send(req, Frontend::INDEX_HTML, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
  }

  static esp_err_t root_css_handler(httpd_req_t *req)
  {
    if (!handle_cors(req))
      return ESP_OK;

    Serial.println("Root CSS requested.");
    httpd_resp_set_type(req, "text/css; charset=utf-8");
    httpd_resp_send(req, Frontend::INDEX_CSS, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
  }

  static esp_err_t root_js_handler(httpd_req_t *req)
  {
    if (!handle_cors(req))
      return ESP_OK;

    httpd_resp_set_type(req, "text/js; charset=utf-8");
    httpd_resp_send(req, Frontend::INDEX_JS, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
  }

  static esp_err_t root_metadata_handler(httpd_req_t *req)
  {
    if (!handle_cors(req))
      return ESP_OK;

    uint32_t send_start_ms = millis();
    char build[1024];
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

    char body[1536];
    int length = snprintf(body, sizeof(body),
                          "{\"serverPort\":%u,\"streamPort\":%u,\"streamIntervalMs\":%u,\"freePSRAM\":%u,\"totalPSRAM\":%u,\"temperatureCelsius\":%.2f,\"build\":%s}",
                          NetworkConstants::SERVER_PORT,
                          NetworkConstants::STREAM_PORT,
                          (unsigned)NetworkConstants::STREAM_INTERVAL_MS,
                          ESP.getFreePsram(),
                          ESP.getPsramSize(),
                          temperatureRead(),
                          build);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, body, length);

    uint32_t send_duration_ms = millis() - send_start_ms;
    if (send_duration_ms > NetworkConstants::SLOW_SEND_THRESHOLD_MS)
    {
      Serial.printf("Metadata took longer than expected to send: %u ms for %u byte data.\n", send_duration_ms, length);
    }
    return ESP_OK;
  }

  static esp_err_t camera_handler(httpd_req_t *req)
  {
    if (!handle_cors(req))
      return ESP_OK;

    Serial.println("Started camera stream.");
    const char *STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
    const char *STREAM_PART = "\r\n--" PART_BOUNDARY "\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

    camera_fb_t *borrowed_frame = nullptr;
    esp_err_t response = httpd_resp_set_type(req, STREAM_CONTENT_TYPE);

    if (NetworkConstants::STREAM_NAGLE_ALGORITHM_DISABLED)
    {
      int socket_descriptor = httpd_req_to_sockfd(req);
      int no_delay = 1;
      setsockopt(socket_descriptor, IPPROTO_TCP, TCP_NODELAY, &no_delay, sizeof(no_delay));
    }

    if (response != ESP_OK)
      return response;

    char *send_buffer = (char *)ps_malloc(NetworkConstants::STREAM_SEND_CAPACITY);
    char header_buffer[NetworkConstants::STREAM_HEADER_CAPACITY];

    if (!send_buffer)
    {
      Serial.println("Could not allocate camera stream send buffer.");
      return ESP_ERR_NO_MEM;
    }

    while (true)
    {
      TickType_t frame_start = xTaskGetTickCount();

      // unsigned long borrow_start = micros();
      borrowed_frame = Sensor::Camera::borrow_frame_buffer();
      // Serial.printf("Took %u μs to borrow frame.\n", micros() - borrow_start);
      if (!borrowed_frame)
      {
        httpd_resp_send_500(req);
        response = ESP_FAIL;
        Serial.println("Frame not found.");
        break;
      }

      if (borrowed_frame->format != CameraConstants::FORMAT)
      {
        Serial.println("The web server received a camera frame with an unsupported format.");
      }
      else
      {
        unsigned long send_start_ms = millis();
        size_t header_length = snprintf(header_buffer, sizeof(header_buffer), STREAM_PART, borrowed_frame->len);

        size_t required_space = header_length + borrowed_frame->len;
        if (required_space > NetworkConstants::STREAM_SEND_CAPACITY)
        {
          Serial.printf("Camera frame too large for send buffer: %u bytes out of %u byte capacity.\n", required_space, NetworkConstants::STREAM_SEND_CAPACITY);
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
          wifi_sta_list_t sta_list;
          esp_wifi_ap_get_sta_list(&sta_list);

          int8_t strength = 0;

          if (sta_list.num > 0)
          {
            strength = sta_list.sta[0].rssi;
          }

          Serial.printf("Camera stream took longer than expected to send: %u ms for %u byte frame (%s) at %d dBm\n",
                        (unsigned)send_duration_ms,
                        (unsigned)required_space,
                        esp_err_to_name(response),
                        strength);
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

    Serial.println("Terminated camera stream.");
    return response;
  }
}

// static const httpd_uri_t hello_world_uri= {
//     .uri       = "/",               // the address at which the resource can be found
//     .method    = HTTP_GET,          // The HTTP method (HTTP_GET, HTTP_POST, ...)
//     .handler   = hello_get_handler, // The function which process the request
//     .user_ctx  = NULL               // Additional user data for context
// };

static const httpd_uri_t uris[] = {
    {.uri = "/",
     .method = HTTP_GET,
     .handler = Handler::root_handler,
     .user_ctx = NULL},
    {.uri = "/index.css",
     .method = HTTP_GET,
     .handler = Handler::root_css_handler,
     .user_ctx = NULL},
    {.uri = "/index.js",
     .method = HTTP_GET,
     .handler = Handler::root_js_handler,
     .user_ctx = NULL},
    {.uri = "/metadata",
     .method = HTTP_GET,
     .handler = Handler::root_metadata_handler,
     .user_ctx = NULL},
};

static const httpd_uri_t camera_stream_uri = {.uri = "/",
                                              .method = HTTP_GET,
                                              .handler = Handler::camera_handler,
                                              .user_ctx = NULL};

int Routes::registerAll(httpd_handle_t *server_handle, httpd_handle_t *stream_handle)
{
  for (const httpd_uri_t &uri : uris)
  {
    if (httpd_register_uri_handler(*server_handle, &uri) != ESP_OK)
    {
      Serial.print(F("Could not register URI "));
      Serial.println(uri.uri);
      return 1;
    }
    Serial.printf("Set up server URI %s\n", uri.uri);
  }
  if (httpd_register_uri_handler(*stream_handle, &camera_stream_uri) != ESP_OK)
  {
    Serial.print(F("Could not register stream URI "));
    Serial.println(camera_stream_uri.uri);
    return 1;
  }
  Serial.println("Set up camera stream URI.");
  return 0;
}
