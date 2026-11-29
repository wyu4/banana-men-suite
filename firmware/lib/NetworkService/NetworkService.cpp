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
#define Phase RobotState::Phase;
#define CHANNEL_WHITELIST NetworkConstants::WIFI_CHANNEL_WHITELIST

// wifi_country_t country_config = {
//   .cc = "JP",
//   .schan = 1,
//   .nchan = 14,
//   .policy = WIFI_COUNTRY_POLICY_MANUAL
// };

wifi_country_t country_config = {
  .cc = "CN",
  .schan = 1,
  .nchan = 13,
  .policy = WIFI_COUNTRY_POLICY_MANUAL
};

// wifi_country_t country_config = {
//   .cc = "01",
//   .schan = 1,
//   .nchan = 13,
//   .policy = WIFI_COUNTRY_POLICY_MANUAL
// };

namespace Cache
{
  static httpd_handle_t server_handle = NULL;
  static httpd_handle_t stream_handle = NULL;
}

void stringify_mac(char* buffer, uint8_t* mac)
{
  snprintf(buffer, 18, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}


int find_clean_channel() {
  // Create array to store channel_strengths
  static const size_t whitelist_count = sizeof(CHANNEL_WHITELIST) / sizeof(CHANNEL_WHITELIST[0]);
  float channel_interference_scores[whitelist_count];
  for (int i = 0; i < whitelist_count; i++) {
    channel_interference_scores[i] = 0.0;
  }

  // Scan the network
  WiFi.mode(WIFI_STA);
  const int network_count = WiFi.scanNetworks(false, true);

  // Iterate through each network and add strength to channel
  for (int i = 0; i < network_count; i++) {
    int channel = WiFi.channel(i);

    int strength_dbm = WiFi.RSSI(i);
    float strength_mw = powf(10, (float)strength_dbm / 10.0f);

    // Add mW strength to interference array
    for (int ci = 0; ci < whitelist_count; ci++) {
      int dt_channel = abs(channel - CHANNEL_WHITELIST[ci]);
      if (dt_channel >= 5) {
        continue;
      }

      channel_interference_scores[ci] += strength_mw * ((5 - dt_channel) / 5.0f);
    }
  }

  Logger.println("--- WiFi channel Scan:");
  float min_interference = channel_interference_scores[0];
  int best_channel = CHANNEL_WHITELIST[0];
  for (int n = 0; n < whitelist_count; n++) {
    float score = channel_interference_scores[n];
    int channel_num = CHANNEL_WHITELIST[n];
    Logger.printf("|   CH%d: %.2emW\n", channel_num, score);
    if (score < min_interference) {
      min_interference = score;
      best_channel = channel_num;
    }
  }
  Logger.println("---");

  WiFi.scanDelete();
  return best_channel;
}

int launch_wifi(void (*on_disconnect)())
{
  size_t password_len = strlen(Credentials::PASSWORD);
  if (password_len < 8 || password_len > 63)
  {
    Logger.println(F("Could not initiate WiFi: Password must be 8-63 characters long."));
    return 1;
  }

  WiFi.setSleep(WIFI_PS_NONE);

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

  int clean_channel = find_clean_channel();
  Logger.printf("Using WiFi channel %d.\n", clean_channel);

  esp_wifi_set_country(&country_config);

  WiFi.mode(WIFI_AP);

  WiFi.onEvent(
    [](WiFiEvent_t event, WiFiEventInfo_t info)
    {
      RobotState::set_robot_enabled(false);
      char stringified[18];
      stringify_mac(stringified, info.wifi_ap_stadisconnected.mac);
      Logger.printf("Client connected (MAC: %s)\n", stringified);
    },
    ARDUINO_EVENT_WIFI_AP_STACONNECTED);

  WiFi.onEvent(
    [on_disconnect](WiFiEvent_t event, WiFiEventInfo_t info)
    {
      RobotState::set_robot_enabled(false);
      char stringified[18];
      stringify_mac(stringified, info.wifi_ap_stadisconnected.mac);
      Logger.printf("Client disconnected (MAC: %s)\n", stringified);
      // A vanished station never sends a TCP FIN, so the websocket would otherwise look alive
      // until the ping timeout. MAX_CLIENTS is 1, so this station was the websocket client.
      SocketHandler::close_session("WiFi client left");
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

  if (!WiFi.softAP(Credentials::SSID, Credentials::PASSWORD, clean_channel, NetworkConstants::SSID_HIDDEN, NetworkConstants::MAX_CLIENTS))
  {
    Logger.println("Failed to create Access Point");
    return 1;
  }

  esp_wifi_set_ps(WIFI_PS_NONE);
  esp_wifi_set_bandwidth(WIFI_IF_AP, NetworkConstants::BANDWIDTH);
  WiFi.setTxPower(WIFI_POWER_19_5dBm);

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
  if (launch_wifi(on_disconnect) != 0)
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