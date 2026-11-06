#include "NetworkService.h"
#include "Routes.h"
#include "WiFi.h"
#include "Credentials.h"
#include "Constants.h"
#include <esp_bt_main.h>
#include <esp_bt.h>
#include <Logger.h>
#include "Commands.h"

using namespace Constants;
using namespace Commands;
#define Phase RobotPhase::Phase;

namespace Cache
{
  static httpd_handle_t server_handle = NULL;
  static httpd_handle_t stream_handle = NULL;
}

void stringify_mac(char* buffer, uint8_t* mac)
{
  snprintf(buffer, 18, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

int launchWiFi(void (*on_disconnect)())
{
  size_t password_len = strlen(Credentials::PASSWORD);
  if (password_len < 8 || password_len > 63)
  {
    Logger.println(F("Could not initiate WiFi: Password must be 8-63 characters long."));
    return 1;
  }

  Logger.print(F("Starting Wifi with SSID \""));
  Logger.print(Credentials::SSID);
  Logger.print(F("\" and password "));
  char hidden_password[password_len + 1];
  for (int i = 0; i < password_len; i++)
  {
    hidden_password[i] = '*';
  }
  hidden_password[password_len] = '\0';

  Logger.print(hidden_password);
  Logger.println(F("..."));

  WiFi.mode(WIFI_AP);

  WiFi.setSleep(false);

  WiFi.onEvent(
    [](WiFiEvent_t event, WiFiEventInfo_t info)
    {
      RobotPhase::set_robot_enabled(false);
      char stringified[18];
      stringify_mac(stringified, info.wifi_ap_stadisconnected.mac);
      Logger.printf("Client connected (MAC: %s)\n", stringified);
    },
    ARDUINO_EVENT_WIFI_AP_STACONNECTED);

  WiFi.onEvent(
    [on_disconnect](WiFiEvent_t event, WiFiEventInfo_t info)
    {
      RobotPhase::set_robot_enabled(false);
      char stringified[18];
      stringify_mac(stringified, info.wifi_ap_stadisconnected.mac);
      Logger.printf("Client disconnected (MAC: %s)\n", stringified);
      if (on_disconnect)
      {
        on_disconnect();
      }
    },
    ARDUINO_EVENT_WIFI_AP_STADISCONNECTED);

  IPAddress local_ip(NetworkConstants::LOCAL_IP);
  IPAddress gateway(NetworkConstants::GATEWAY);
  IPAddress subnet(NetworkConstants::SUBNET);

  if (!WiFi.softAPConfig(local_ip, gateway, subnet))
  {
    Logger.println("Failed to configure AP IP");
    return 1;
  }

  if (!WiFi.softAP(Credentials::SSID, Credentials::PASSWORD, NetworkConstants::WIFI_CHANNEL, NetworkConstants::SSID_HIDDEN, NetworkConstants::MAX_CLIENTS))
  {
    Logger.println("Failed to create Access Point");
    return 1;
  }

  esp_wifi_set_bandwidth(WIFI_IF_AP, NetworkConstants::BANDWIDTH);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);

  Logger.println("Access Point created!");
  Logger.print("AP IP Address: ");
  Logger.println(WiFi.softAPIP());
  return 0;
}

httpd_config_t create_server_config()
{
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.stack_size = NetworkConstants::STACK_SIZE;
  config.server_port = NetworkConstants::SERVER_PORT;
  config.core_id = 0;
  // config.close_fn = [](httpd_handle_t, int sockfd) {
  //   Logger.println("Server client connection closed.");
  //   RobotPhase::set_robot_enabled(false);
  //   close(sockfd);
  //   };


  return config;
}

httpd_config_t create_stream_config()
{
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = NetworkConstants::STREAM_PORT;
  config.send_wait_timeout = NetworkConstants::STREAM_SEND_TIMEOUT_S;
  config.recv_wait_timeout = NetworkConstants::STREAM_RECV_TIMEOUT_S;
  config.lru_purge_enable = NetworkConstants::EVICT_STALE;
  config.ctrl_port += 1;
  config.core_id = 0;
  return config;
}

int NetworkService::start(void (*on_disconnect)())
{
  // Disable bluetooth
  esp_bluedroid_disable();
  esp_bluedroid_deinit();
  esp_bt_controller_disable();
  esp_bt_controller_deinit();
  esp_bt_controller_mem_release(ESP_BT_MODE_BLE);

  // Start the WiFi
  if (launchWiFi(on_disconnect) != 0)
  {
    return 1;
  }

  // Start the web server
  httpd_config_t server_config = create_server_config(), stream_config = create_stream_config();

  esp_err_t start_resp = httpd_start(&Cache::server_handle, &server_config);
  if (start_resp != ESP_OK)
  {
    Logger.printf("Could not start Web Server: (%s)\n", esp_err_to_name(start_resp));
    return 1;
  }

  start_resp = httpd_start(&Cache::stream_handle, &stream_config);
  if (start_resp != ESP_OK)
  {
    Logger.printf("Could not start streaming Web Server: (%s)\n", esp_err_to_name(start_resp));
    return 1;
  }

  // Register URIs
  if (Routes::registerAll(&Cache::server_handle, &Cache::stream_handle) != 0)
  {
    return 1;
  }

  return 0;
}

void NetworkService::end()
{
  if (Cache::server_handle)
  {
    httpd_stop(Cache::server_handle);
    Cache::server_handle = NULL;
  }

  if (Cache::stream_handle)
  {
    httpd_stop(Cache::stream_handle);
    Cache::stream_handle = NULL;
  }
}