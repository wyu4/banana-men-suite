#include "Network.h"
#include "WiFi.h"
#include "Credentials.h"

bool Network::is_connected()
{
  return WiFi.status() != WL_CONNECTED;
}

int Network::launch()
{
  Serial.print(F("Connecting to Wifi "));
  Serial.print(Credentials::SSID);
  Serial.println(F("..."));
  WiFi.begin(Credentials::SSID, Credentials::PASSWORD);

  while (Network::is_connected())
  {
    delay(500);
  }

  delay(1000);

  Serial.println(F("Connected."));
  return 0;
}