/**
 * wifi_manager.cpp
 * Implementation of WiFi manager
 */

#include "wifi_manager.h"

// Static member initialization
unsigned long WiFiManager::last_reconnect_attempt = 0;
bool WiFiManager::was_connected = false;

void WiFiManager::begin() {
  DEBUG_PRINTLN("WiFi: Initializing...");
  DEBUG_PRINT("WiFi: Connecting to ");
  DEBUG_PRINTLN(WIFI_SSID);
  
  // Set WiFi mode
  WiFi.mode(WIFI_STA);
  
  // Set hostname
  WiFi.setHostname("ESP32-DiningSystem");
  
  // Begin connection
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  last_reconnect_attempt = millis();
}

void WiFiManager::update() {
  bool is_connected = (WiFi.status() == WL_CONNECTED);
  
  // Check for disconnection
  if (was_connected && !is_connected) {
    DEBUG_PRINTLN("WiFi: Connection lost");
  }
  
  // Check for new connection
  if (!was_connected && is_connected) {
    DEBUG_PRINTLN("WiFi: Connected");
    DEBUG_PRINT("WiFi: IP address: ");
    DEBUG_PRINTLN(WiFi.localIP());
  }
  
  // Auto-reconnect if disconnected
  if (!is_connected && 
      (millis() - last_reconnect_attempt > WIFI_RECONNECT_INTERVAL_MS)) {
    DEBUG_PRINTLN("WiFi: Attempting reconnect...");
    WiFi.reconnect();
    last_reconnect_attempt = millis();
  }
  
  was_connected = is_connected;
}

bool WiFiManager::isConnected() {
  return (WiFi.status() == WL_CONNECTED);
}

String WiFiManager::getIPAddress() {
  if (!isConnected()) {
    return "Not connected";
  }
  return WiFi.localIP().toString();
}

int WiFiManager::getRSSI() {
  if (!isConnected()) {
    return 0;
  }
  return WiFi.RSSI();
}

void WiFiManager::disconnect() {
  DEBUG_PRINTLN("WiFi: Disconnecting...");
  WiFi.disconnect();
  was_connected = false;
}

bool WiFiManager::reconnect(unsigned long timeout_ms) {
  DEBUG_PRINTLN("WiFi: Reconnecting...");
  
  WiFi.reconnect();
  
  unsigned long start_time = millis();
  while (!isConnected() && (millis() - start_time < timeout_ms)) {
    delay(100);
  }
  
  if (isConnected()) {
    DEBUG_PRINTLN("WiFi: Reconnected successfully");
    DEBUG_PRINT("WiFi: IP address: ");
    DEBUG_PRINTLN(WiFi.localIP());
    was_connected = true;
    return true;
  } else {
    DEBUG_PRINTLN("WiFi: Reconnection failed");
    return false;
  }
}

