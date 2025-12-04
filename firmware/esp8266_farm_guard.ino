/*
 * ESP8266 Smart Farm Guard System
 * Features: Motion Detection, WiFi, Vercel API Integration
 * Hardware: ESP8266 + HC-SR04 + 2-Pin 5V Buzzer + LED
 */

#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>

// Include WiFi credentials
#include "secrets.h"

// Pin Configuration
const int TRIG_PIN = D1;      // GPIO5 - HC-SR04 TRIG
const int ECHO_PIN = D2;      // GPIO4 - HC-SR04 ECHO
const int BUZZER_PIN = D3;    // GPIO0 - 2-Pin 5V Buzzer
const int LED_PIN = D4;       // GPIO2 - Status LED

// Motion Detection Settings
const int MOTION_THRESHOLD_CM = 100;  // Detect motion within 100cm
const int MOTION_COOLDOWN_MS = 5000;  // Wait 5 seconds between detections
const int SENSOR_READINGS = 3;        // Number of readings to average

// Vercel API Configuration
const char* VERCEL_API_URL = "https://threatdetection-rjmoovfjx-pratham-ss-projects.vercel.app";
const char* MOTION_ENDPOINT = "/api/motion";
const char* BUZZER_ENDPOINT = "/api/buzzer";

// System Variables
unsigned long lastMotionTime = 0;
bool motionDetected = false;
int motionCount = 0;
bool buzzerActive = false;
unsigned long buzzerStartTime = 0;
const unsigned long BUZZER_TIMEOUT = 10000; // 10 seconds max

// WiFi Client
WiFiClient client;
HTTPClient http;

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== ESP8266 SMART FARM GUARD SYSTEM ===");
  Serial.println("Hardware: ESP8266 + HC-SR04 + Buzzer + LED");
  Serial.println("Cloud: Vercel API Integration");
  
  // Initialize pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  
  // Turn off buzzer initially
  digitalWrite(BUZZER_PIN, LOW);
  
  // Connect to WiFi
  connectToWiFi();
  
  // Test hardware
  testHardware();
  
  Serial.println("System ready! Monitoring for motion...");
  Serial.printf("Vercel API: %s\n", VERCEL_API_URL);
  Serial.printf("Motion threshold: %dcm\n", MOTION_THRESHOLD_CM);
}

void loop() {
  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected! Reconnecting...");
    connectToWiFi();
    return;
  }
  
  // Check for motion
  if (checkMotion()) {
    if (!motionDetected && (millis() - lastMotionTime) > MOTION_COOLDOWN_MS) {
      motionDetected = true;
      motionCount++;
      lastMotionTime = millis();
      
      Serial.printf("🚨 Motion detected! Count: %d\n", motionCount);
      
      // Visual feedback
      blinkLED(5);
      
      // Send motion alert to Vercel
      sendMotionAlert();
    }
  } else {
    motionDetected = false;
  }
  
  // Manage buzzer timeout
  if (buzzerActive && (millis() - buzzerStartTime) > BUZZER_TIMEOUT) {
    Serial.println("🔇 Buzzer timeout - turning off");
    digitalWrite(BUZZER_PIN, LOW);
    buzzerActive = false;
  }
  
  delay(100);
}

// Motion detection with averaging
bool checkMotion() {
  long totalDistance = 0;
  int validReadings = 0;
  
  for (int i = 0; i < SENSOR_READINGS; i++) {
    long distance = measureDistance();
    if (distance > 0 && distance < 400) { // Valid range 0-400cm
      totalDistance += distance;
      validReadings++;
    }
    delay(50);
  }
  
  if (validReadings > 0) {
    int avgDistance = totalDistance / validReadings;
    Serial.printf("📏 Distance: %dcm (avg of %d readings)\n", avgDistance, validReadings);
    return avgDistance < MOTION_THRESHOLD_CM;
  }
  
  return false;
}

// Measure distance using HC-SR04
long measureDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  
  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30ms timeout
  long distance = duration * 0.034 / 2;
  
  return distance;
}

// Send motion alert to Vercel API
void sendMotionAlert() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ WiFi not connected - cannot send alert");
    return;
  }
  
  Serial.println("📡 Sending motion alert to Vercel...");
  
  // Create JSON payload
  StaticJsonDocument<200> doc;
  doc["deviceId"] = "ESP8266_FARM_GUARD_001";
  doc["motionCount"] = motionCount;
  doc["distance"] = measureDistance();
  doc["timestamp"] = millis();
  doc["location"] = "Farm Perimeter";
  
  String jsonString;
  serializeJson(doc, jsonString);
  
  // Send HTTP POST
  String url = String(VERCEL_API_URL) + String(MOTION_ENDPOINT);
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  
  int httpResponseCode = http.POST(jsonString);
  
  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.printf("✅ Motion alert sent! HTTP: %d\n", httpResponseCode);
    Serial.printf("Response: %s\n", response.c_str());
    
    // Parse response for buzzer action
    if (response.indexOf("buzzer") != -1) {
      Serial.println("🔊 Activating buzzer from Vercel response");
      activateBuzzer(5000); // 5 seconds
    }
  } else {
    Serial.printf("❌ Motion alert failed! HTTP: %d\n", httpResponseCode);
    Serial.printf("Error: %s\n", http.errorToString(httpResponseCode).c_str());
  }
  
  http.end();
}

// Activate buzzer for specified duration
void activateBuzzer(int duration) {
  Serial.printf("🔊 Activating buzzer for %dms\n", duration);
  digitalWrite(BUZZER_PIN, HIGH);
  buzzerActive = true;
  buzzerStartTime = millis();
  
  // Schedule turn off
  if (duration > 0) {
    delay(duration);
    digitalWrite(BUZZER_PIN, LOW);
    buzzerActive = false;
    Serial.println("🔇 Buzzer deactivated");
  }
}

// Test buzzer manually
void testBuzzer() {
  Serial.println("🧪 Testing buzzer...");
  activateBuzzer(1000); // 1 second test
}

// WiFi connection
void connectToWiFi() {
  Serial.print("📶 Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi connected!");
    Serial.printf("📡 IP Address: %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("📶 Signal Strength: %ddBm\n", WiFi.RSSI());
    
    // Blink LED to show WiFi connected
    blinkLED(3);
  } else {
    Serial.println("\n❌ WiFi connection failed!");
    Serial.println("🔄 Retrying in 5 seconds...");
    delay(5000);
  }
}

// Hardware testing
void testHardware() {
  Serial.println("🔧 Testing hardware components...");
  
  // Test LED
  Serial.println("💡 Testing LED...");
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(200);
    digitalWrite(LED_PIN, LOW);
    delay(200);
  }
  
  // Test buzzer
  Serial.println("🔊 Testing buzzer...");
  testBuzzer();
  
  // Test ultrasonic sensor
  Serial.println("📏 Testing ultrasonic sensor...");
  for (int i = 0; i < 3; i++) {
    long distance = measureDistance();
    Serial.printf("Reading %d: %dcm\n", i+1, distance);
    delay(500);
  }
  
  Serial.println("✅ Hardware test completed!");
}

// LED blinking utility
void blinkLED(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(100);
    digitalWrite(LED_PIN, LOW);
    delay(100);
  }
}

// Serial command handler
void handleSerialCommands() {
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    
    if (command == "test") {
      Serial.println("🧪 Running hardware test...");
      testHardware();
    }
    else if (command == "buzzer") {
      Serial.println("🔊 Testing buzzer...");
      testBuzzer();
    }
    else if (command == "motion") {
      Serial.println("📏 Testing motion detection...");
      if (checkMotion()) {
        Serial.println("✅ Motion detected!");
      } else {
        Serial.println("❌ No motion detected");
      }
    }
    else if (command == "wifi") {
      Serial.printf("📶 WiFi Status: %s\n", WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected");
      if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("IP: %s\n", WiFi.localIP().toString().c_str());
        Serial.printf("RSSI: %ddBm\n", WiFi.RSSI());
      }
    }
    else if (command == "help") {
      Serial.println("📋 Available commands:");
      Serial.println("  test    - Run hardware test");
      Serial.println("  buzzer  - Test buzzer");
      Serial.println("  motion  - Test motion detection");
      Serial.println("  wifi    - Show WiFi status");
      Serial.println("  help    - Show this help");
    }
    else {
      Serial.printf("❓ Unknown command: %s\n", command.c_str());
      Serial.println("Type 'help' for available commands");
    }
  }
}
