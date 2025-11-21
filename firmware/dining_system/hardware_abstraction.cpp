/**
 * hardware_abstraction.cpp
 * Implementation of hardware abstraction layer
 */

#include "hardware_abstraction.h"
#include "oled_ui.h"
#include "rfid_reader.h"
#include "ir_presence.h"
#include "camera_module.h"
#include "wifi_manager.h"
#include "storage_manager.h"

// Static member initialization
bool HardwareAbstraction::camera_initialized = false;
bool HardwareAbstraction::oled_initialized = false;
bool HardwareAbstraction::rfid_initialized = false;
bool HardwareAbstraction::wifi_initialized = false;

bool HardwareAbstraction::initializeAll() {
  DEBUG_PRINTLN("\n=== Initializing Hardware ===");
  
  // Initialize Serial (if not used by keypad)
#if ENABLE_SERIAL_DEBUG && (KEYPAD_ROW1_PIN != 1) && (KEYPAD_ROW2_PIN != 3)
  Serial.begin(115200);
  delay(100);
  DEBUG_PRINTLN("Serial initialized");
#endif

  // Initialize built-in LED pins
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);
  
  // Initialize storage (SPIFFS)
#if USE_SPIFFS
  if (StorageManager::begin()) {
    DEBUG_PRINTLN("[OK] Storage initialized");
  } else {
    DEBUG_PRINTLN("[WARN] Storage init failed - continuing without storage");
  }
#endif

  // Initialize OLED display (critical)
  oled_initialized = OledUI::begin();
  if (oled_initialized) {
    DEBUG_PRINTLN("[OK] OLED initialized");
    OledUI::clear();
    OledUI::showMessage("Initializing...", 0);
  } else {
    DEBUG_PRINTLN("[ERROR] OLED init failed");
    return false;  // Cannot proceed without display
  }

  // Initialize IR sensor
  IRPresence::begin();
  DEBUG_PRINTLN("[OK] IR sensor initialized");
  OledUI::showMessage("IR sensor OK", 1);
  delay(500);

  // Initialize RFID reader
  rfid_initialized = RFIDReader::begin();
  if (rfid_initialized) {
    DEBUG_PRINTLN("[OK] RFID initialized");
    OledUI::showMessage("RFID OK", 2);
  } else {
    DEBUG_PRINTLN("[WARN] RFID init failed - continuing without RFID");
    OledUI::showMessage("RFID: WARN", 2);
  }
  delay(500);

  // Initialize camera
  camera_initialized = CameraModule::begin();
  if (camera_initialized) {
    DEBUG_PRINTLN("[OK] Camera initialized");
    OledUI::showMessage("Camera OK", 3);
  } else {
    DEBUG_PRINTLN("[ERROR] Camera init failed");
    OledUI::showMessage("Camera: FAIL", 3);
    // Camera is critical - but we can continue for testing
  }
  delay(500);

  // Initialize WiFi (non-blocking)
  OledUI::showMessage("WiFi connecting...", 4);
  WiFiManager::begin();
  
  // Wait for WiFi connection (with timeout)
  unsigned long wifi_start = millis();
  while (!WiFiManager::isConnected() && (millis() - wifi_start < WIFI_TIMEOUT_MS)) {
    WiFiManager::update();
    delay(100);
  }
  
  wifi_initialized = WiFiManager::isConnected();
  if (wifi_initialized) {
    DEBUG_PRINTLN("[OK] WiFi connected");
    DEBUG_PRINT("IP: ");
    DEBUG_PRINTLN(WiFiManager::getIPAddress());
    OledUI::showMessage("WiFi: " + WiFiManager::getIPAddress(), 5);
  } else {
    DEBUG_PRINTLN("[WARN] WiFi not connected - offline mode");
    OledUI::showMessage("WiFi: Offline", 5);
  }
  delay(1000);

  // Show ready message
  OledUI::clear();
  OledUI::showMessage(MSG_WELCOME, 0);
  flashIndicator(3, 200);
  
  DEBUG_PRINTLN("=== Hardware Init Complete ===\n");
  return true;
}

void HardwareAbstraction::deinitializeForSleep() {
  DEBUG_PRINTLN("Deinitializing hardware for sleep...");
  
  // Power down camera
  if (camera_initialized) {
    CameraModule::powerDown();
  }
  
  // Clear OLED and turn off
  if (oled_initialized) {
    OledUI::clear();
    OledUI::sleep();
  }
  
  // Turn off indicator LED
  digitalWrite(FLASH_LED_PIN, LOW);
  
  DEBUG_PRINTLN("Hardware deinitialized for sleep");
}

void HardwareAbstraction::wakeFromSleep() {
  DEBUG_PRINTLN("Waking hardware from sleep...");
  
  // Wake OLED
  if (oled_initialized) {
    OledUI::wake();
    OledUI::clear();
    OledUI::showMessage(MSG_WELCOME, 0);
  }
  
  // Power up camera
  if (camera_initialized) {
    CameraModule::powerUp();
  }
  
  // Flash indicator
  flashIndicator(1, 100);
  
  DEBUG_PRINTLN("Hardware wake complete");
}

SystemStatus HardwareAbstraction::getSystemStatus() {
  SystemStatus status;
  status.wifi_connected = WiFiManager::isConnected();
  status.camera_ready = camera_initialized;
  status.oled_ready = oled_initialized;
  status.rfid_ready = rfid_initialized;
  status.ir_sensor_active = IRPresence::isPresenceDetected();
  status.offline_mode = !status.wifi_connected;
  status.uptime_ms = millis();
  status.free_heap = ESP.getFreeHeap();
  status.ip_address = WiFiManager::getIPAddress();
  return status;
}

void HardwareAbstraction::flashIndicator(int times, int duration_ms) {
  for (int i = 0; i < times; i++) {
    digitalWrite(FLASH_LED_PIN, HIGH);
    delay(duration_ms);
    digitalWrite(FLASH_LED_PIN, LOW);
    if (i < times - 1) {
      delay(duration_ms);
    }
  }
}

bool HardwareAbstraction::isSystemReady() {
  // Minimum requirements: OLED must work
  // Camera and WiFi preferred but not critical
  return oled_initialized;
}

