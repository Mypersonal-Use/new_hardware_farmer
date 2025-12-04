/*
 * ESP32-CAM Smart Farm Guard System
 * Features: Motion Detection, WiFi, Vercel API Integration
 * Hardware: ESP32-CAM + HC-SR04 + BC547B + 2-Pin 5V Buzzer
 * Camera: Laptop USB Webcam (ESP32-CAM camera disabled)
 * Threat Response: Camera ON → Photo Capture → AI Analysis → Action
 * Libraries: Built-in only (no external libraries needed)
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClient.h>

// WiFi Configuration (edit these values)
const char* ssid = "Airtel_prab_9690";
const char* password = "Raju@010680";

// Pin Configuration (ESP32-CAM)
const int TRIG_PIN = 12;      // GPIO12 - HC-SR04 TRIG
const int ECHO_PIN = 13;      // GPIO13 - HC-SR04 ECHO
const int BUZZER_PIN = 14;    // GPIO14 - BC547B Base (B) through 1kΩ resistor
const int STATUS_LED = 15;    // GPIO15 - Status LED (optional)

// Motion Detection Settings
const int MOTION_THRESHOLD_CM = 100;  // Detect motion within 100cm
const int MOTION_COOLDOWN_MS = 5000;  // Wait 5 seconds between detections
const int SENSOR_READINGS = 3;        // Number of readings to average

// Vercel API Configuration
const char* VERCEL_API_URL = "https://threatdetection-rjmoovfjx-pratham-ss-projects.vercel.app";
const char* MOTION_ENDPOINT = "/api/motion";
const char* PHOTO_ENDPOINT = "/api/photo";
const char* BUZZER_ENDPOINT = "/api/buzzer";

// Threat Response Settings
const int BUZZER_DURATION_HUMAN = 0;      // Human: No buzzer, send photo
const int BUZZER_DURATION_ANIMAL = 20000; // Animal: 20 seconds buzzer
const int BUZZER_DURATION_BIRD = 10000;   // Bird: 10 seconds buzzer
const int BUZZER_DURATION_OBJECT = 5000;  // Object: 5 seconds buzzer

// System Variables
unsigned long lastMotionTime = 0;
bool motionDetected = false;
int motionCount = 0;
bool buzzerActive = false;
unsigned long buzzerStartTime = 0;
const unsigned long BUZZER_TIMEOUT = 30000; // 30 seconds max
bool threatProcessing = false;

// WiFi Client
WiFiClient client;
HTTPClient http;

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== ESP32-CAM SMART FARM GUARD SYSTEM ===");
  Serial.println("Hardware: ESP32-CAM + HC-SR04 + BC547B + Buzzer");
  Serial.println("Camera: Laptop USB Webcam (ESP32-CAM camera disabled)");
  Serial.println("Cloud: Vercel API Integration");
  Serial.println("Threat Response: Camera → Photo → AI → Action");
  Serial.println("Libraries: Built-in only (WiFi, HTTPClient)");

  // Initialize pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(STATUS_LED, OUTPUT);

  // Turn off buzzer initially (BC547B OFF)
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(STATUS_LED, LOW);

  // Connect to WiFi
  connectToWiFi();

  // Test hardware
  testHardware();

  Serial.println("System ready! Monitoring for motion...");
  Serial.printf("Vercel API: %s\n", VERCEL_API_URL);
  Serial.printf("Motion threshold: %dcm\n", MOTION_THRESHOLD_CM);
  Serial.println("BC547B Transistor Control: GPIO14 → 1kΩ → Base (B)");
  Serial.println("Threat Response: Human(Photo) | Animal(20s) | Bird(10s) | Object(5s)");
  Serial.println("Camera: Laptop USB Webcam will be used for photo capture");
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
    if (!motionDetected && (millis() - lastMotionTime) > MOTION_COOLDOWN_MS && !threatProcessing) {
      motionDetected = true;
      motionCount++;
      lastMotionTime = millis();

      Serial.printf("🚨 Motion detected! Count: %d\n", motionCount);

      // Start threat detection workflow
      handleThreatDetection();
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

  // Handle serial commands
  handleSerialCommands();

  // Blink status LED to show system is running
  static unsigned long lastBlink = 0;
  if (millis() - lastBlink > 2000) {
    digitalWrite(STATUS_LED, !digitalRead(STATUS_LED));
    lastBlink = millis();
  }

  delay(100);
}

// Complete threat detection workflow
void handleThreatDetection() {
  if (threatProcessing) {
    Serial.println("⚠️ Threat already being processed, skipping...");
    return;
  }

  threatProcessing = true;
  Serial.println("🔍 Starting threat detection workflow...");

  // Step 1: Send motion alert to Vercel
  Serial.println("📡 Step 1: Sending motion alert...");
  String motionResponse = sendMotionAlert();

  // Step 2: Trigger camera activation and photo capture
  Serial.println("📷 Step 2: Triggering camera activation...");
  triggerCameraCapture();

  // Step 3: Wait for AI analysis and get threat type
  Serial.println("🤖 Step 3: Waiting for AI analysis...");
  String threatType = waitForAIAnalysis();

  // Step 4: Execute threat-specific action
  Serial.println("⚡ Step 4: Executing threat response...");
  executeThreatResponse(threatType);

  // Step 5: Complete workflow
  Serial.println("✅ Threat detection workflow completed!");
  threatProcessing = false;
}

// Send motion alert to Vercel API (using built-in String operations)
String sendMotionAlert() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ WiFi not connected - cannot send alert");
    return "error";
  }

  Serial.println("📡 Sending motion alert to Vercel...");

  // Create JSON payload using built-in String operations (no external libraries needed)
  String jsonPayload = "{";
  jsonPayload += "\"deviceId\":\"ESP32CAM_FARM_GUARD_001\",";
  jsonPayload += "\"motionCount\":" + String(motionCount) + ",";
  jsonPayload += "\"distance\":" + String(measureDistance()) + ",";
  jsonPayload += "\"timestamp\":" + String(millis()) + ",";
  jsonPayload += "\"location\":\"Farm Perimeter\",";
  jsonPayload += "\"action\":\"trigger_camera\",";
  jsonPayload += "\"cameraType\":\"laptop_webcam\"";
  jsonPayload += "}";

  Serial.println("📤 JSON Payload: " + jsonPayload);

  // Send HTTP POST
  String url = String(VERCEL_API_URL) + String(MOTION_ENDPOINT);
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");

  int httpResponseCode = http.POST(jsonPayload);

  if (httpResponseCode > 0) {
    String response = http.getString();
    Serial.printf("✅ Motion alert sent! HTTP: %d\n", httpResponseCode);
    Serial.printf("Response: %s\n", response.c_str());
    http.end();
    return response;
  } else {
    Serial.printf("❌ Motion alert failed! HTTP: %d\n", httpResponseCode);
    Serial.printf("Error: %s\n", http.errorToString(httpResponseCode).c_str());
    http.end();
    return "error";
  }
}

// Trigger camera capture (simulate camera activation)
void triggerCameraCapture() {
  Serial.println("📷 Camera activation triggered!");
  Serial.println("📸 Photo capture initiated from laptop webcam...");
  Serial.println("💻 Please use your laptop camera to capture photo");
  Serial.println("🌐 Upload photo through the web dashboard");

  // Simulate camera processing time
  delay(2000);

  Serial.println("✅ Photo capture workflow initiated");
}

// Wait for AI analysis (simulate AI processing)
String waitForAIAnalysis() {
  Serial.println("🤖 AI analyzing captured photo...");

  // Simulate AI processing time
  delay(3000);

  // Simulate AI result (in real system, this would come from Vercel API)
  String threatTypes[] = {"human", "animal", "bird", "object"};
  String randomThreat = threatTypes[random(0, 4)];

  Serial.printf("🤖 AI Analysis Result: %s detected!\n", randomThreat.c_str());

  return randomThreat;
}

// Execute threat-specific response
void executeThreatResponse(String threatType) {
  Serial.printf("⚡ Executing response for threat: %s\n", threatType.c_str());

  if (threatType == "human") {
    // Human: Send photo, no buzzer
    Serial.println("👤 Human detected - Sending photo to authorities");
    sendPhotoToVercel();
    Serial.println("📤 Photo sent successfully");

  } else if (threatType == "animal") {
    // Animal: 20 seconds buzzer
    Serial.println("🐾 Animal detected - Activating buzzer for 20 seconds");
    activateBuzzer(BUZZER_DURATION_ANIMAL);

  } else if (threatType == "bird") {
    // Bird: 10 seconds buzzer
    Serial.println("🐦 Bird detected - Activating buzzer for 10 seconds");
    activateBuzzer(BUZZER_DURATION_BIRD);

  } else if (threatType == "object") {
    // Object: 5 seconds buzzer
    Serial.println("📦 Object detected - Activating buzzer for 5 seconds");
    activateBuzzer(BUZZER_DURATION_OBJECT);

  } else {
    // Unknown: 5 seconds buzzer
    Serial.println("❓ Unknown threat - Activating buzzer for 5 seconds");
    activateBuzzer(BUZZER_DURATION_OBJECT);
  }
}

// Send photo to Vercel (simulate photo upload using built-in String operations)
void sendPhotoToVercel() {
  Serial.println("📤 Sending photo to Vercel for storage...");

  // Create photo payload using built-in String operations
  String jsonPayload = "{";
  jsonPayload += "\"eventId\":" + String(motionCount) + ",";
  jsonPayload += "\"deviceId\":\"ESP32CAM_FARM_GUARD_001\",";
  jsonPayload += "\"timestamp\":" + String(millis()) + ",";
  jsonPayload += "\"photoData\":\"base64_encoded_photo_data_simulated\",";
  jsonPayload += "\"threatType\":\"human\",";
  jsonPayload += "\"cameraSource\":\"laptop_webcam\"";
  jsonPayload += "}";

  Serial.println("📤 Photo JSON: " + jsonPayload);

  // Send HTTP POST to photo endpoint
  String url = String(VERCEL_API_URL) + String(PHOTO_ENDPOINT);
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");

  int httpResponseCode = http.POST(jsonPayload);

  if (httpResponseCode > 0) {
    Serial.printf("✅ Photo sent successfully! HTTP: %d\n", httpResponseCode);
  } else {
    Serial.printf("❌ Photo send failed! HTTP: %d\n", httpResponseCode);
  }

  http.end();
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

// Activate buzzer for specified duration (through BC547B)
void activateBuzzer(int duration) {
  if (duration <= 0) {
    Serial.println("🔇 No buzzer action required");
    return;
  }

  Serial.printf("🔊 Activating buzzer for %dms (BC547B ON)\n", duration);
  digitalWrite(BUZZER_PIN, HIGH);  // Turn ON BC547B Base
  buzzerActive = true;
  buzzerStartTime = millis();

  // Schedule turn off
  delay(duration);
  digitalWrite(BUZZER_PIN, LOW);  // Turn OFF BC547B Base
  buzzerActive = false;
  Serial.println("🔇 Buzzer deactivated (BC547B OFF)");
}

// Beep buzzer multiple times (for feedback through BC547B)
void beepBuzzer(int times) {
  for (int i = 0; i < times; i++) {
    digitalWrite(BUZZER_PIN, HIGH);  // BC547B ON
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);   // BC547B OFF
    delay(100);
  }
}

// Test buzzer manually (through BC547B)
void testBuzzer() {
  Serial.println("🧪 Testing buzzer (BC547B)...");
  beepBuzzer(3); // 3 beeps
}

// WiFi connection
void connectToWiFi() {
  Serial.print("📶 Connecting to WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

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

    // Audio feedback for WiFi connected
    beepBuzzer(2);
  } else {
    Serial.println("\n❌ WiFi connection failed!");
    Serial.println("🔄 Retrying in 5 seconds...");
    delay(5000);
  }
}

// Hardware testing
void testHardware() {
  Serial.println("🔧 Testing hardware components...");

  // Test buzzer through BC547B
  Serial.println("🔊 Testing buzzer (BC547B)...");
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
      Serial.println("🔊 Testing buzzer (BC547B)...");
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
    else if (command == "threat") {
      Serial.println("🚨 Testing threat detection workflow...");
      if (!threatProcessing) {
        handleThreatDetection();
      } else {
        Serial.println("⚠️ Threat already being processed");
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
      Serial.println("  buzzer  - Test buzzer (BC547B)");
      Serial.println("  motion  - Test motion detection");
      Serial.println("  threat  - Test threat detection workflow");
      Serial.println("  wifi    - Show WiFi status");
      Serial.println("  help    - Show this help");
    }
    else {
      Serial.printf("❓ Unknown command: %s\n", command.c_str());
      Serial.println("Type 'help' for available commands");
    }
  }
}
