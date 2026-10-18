#include <Arduino.h>
#include "Network.h"
#include "Sensor.h"

void setup()
{
  Serial.begin(115200);
  delay(1000);
  Sensor::Camera::init();
  Network::start();
}

uint32_t last_print = 0;
void loop()
{
  // if (millis() - last_print >= 500) {
  //   Serial.printf("Ram: %u kb\n", ESP.getPsramSize() / 1000);
  //   last_print = millis();
  // }
}

// #include <WiFi.h>

// void setup() {
//   Serial.begin(115200);
//   WiFi.mode(WIFI_STA);
//   WiFi.disconnect();
//   delay(100);
  
//   // Perform scan
//   int n = WiFi.scanNetworks();
  
//   // Count APs per channel (Example for 2.4GHz: 1-11)
//   int channelCounts[13] = {0};
  
//   for (int i = 0; i < n; i++) {
//     int ch = WiFi.channel(i);
//     if (ch > 0 && ch < 13) {
//       channelCounts[ch]++;
//     }
//   }

//   // Find least busy channel
//   int minCount = 999;
//   int leastBusy = 1;
//   for (int i = 1; i < 12; i++) {
//     if (channelCounts[i] < minCount) {
//       minCount = channelCounts[i];
//       leastBusy = i;
//     }
//   }
  
//   Serial.printf("Least busy channel: %d with %d networks\n", leastBusy, minCount);
//   WiFi.scanDelete();
// }

// void loop() {}   