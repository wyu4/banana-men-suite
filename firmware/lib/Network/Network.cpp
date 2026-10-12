#include "Network.h"
#include "WiFi.h"
#include "Credentials.h"

int Network::launch()
{
  size_t password_len = strlen(Credentials::PASSWORD);
  if (0 < password_len && password_len < 8)
  {
    Serial.println(F("[Network::launch()] Could not initiate WiFi: Password must be between 0-8 characters long."));
    return 1;
  }

  Serial.print(F("Starting Wifi with SSID "));
  Serial.print(Credentials::SSID);
  Serial.print(F(" and password "));
  char hidden_password[password_len + 1];
  for (int i = 0; i < password_len; i++)
  {
    hidden_password[i] = '*';
  }
  hidden_password[password_len] = '\0';

  Serial.print(hidden_password);
  Serial.println(F("..."));

  WiFi.mode(WIFI_AP);
  WiFi.softAP(Credentials::SSID, Credentials::PASSWORD);
  return 0;
}

void Network::end()
{
  WiFi.softAPdisconnect(true);
}