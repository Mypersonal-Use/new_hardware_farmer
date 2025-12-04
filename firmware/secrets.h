/*
 * ESP8266 Farm Guard - WiFi Configuration
 * Store your WiFi credentials here
 * IMPORTANT: Never commit this file to version control!
 */

#ifndef SECRETS_H
#define SECRETS_H

// WiFi Configuration
#define WIFI_SSID "Airtel_prab_9690"        // Your WiFi network name
#define WIFI_PASSWORD "Raju@010680"          // Your WiFi password

// Device Configuration
#define DEVICE_ID "ESP8266_FARM_GUARD_001"   // Unique device identifier
#define DEVICE_LOCATION "Farm Perimeter"     // Location description

// Optional: WiFi Settings (advanced users)
#define WIFI_TIMEOUT_MS 20000                // WiFi connection timeout
#define WIFI_RETRY_ATTEMPTS 20               // Number of connection attempts

#endif // SECRETS_H
