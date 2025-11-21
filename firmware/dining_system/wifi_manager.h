/**
 * wifi_manager.h
 * WiFi connection manager with auto-reconnect
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include "config.h"

/**
 * WiFi Manager
 * Handles WiFi connection and automatic reconnection
 */
class WiFiManager {
public:
  /**
   * Initialize WiFi
   */
  static void begin();
  
  /**
   * Update WiFi status (call in loop)
   * Handles automatic reconnection
   */
  static void update();
  
  /**
   * Check if connected to WiFi
   * @return true if connected
   */
  static bool isConnected();
  
  /**
   * Get IP address
   * @return IP address as string
   */
  static String getIPAddress();
  
  /**
   * Get WiFi signal strength
   * @return RSSI in dBm
   */
  static int getRSSI();
  
  /**
   * Disconnect from WiFi
   */
  static void disconnect();
  
  /**
   * Reconnect to WiFi
   * @param timeout_ms Timeout for connection
   * @return true if connected
   */
  static bool reconnect(unsigned long timeout_ms = WIFI_TIMEOUT_MS);

private:
  static unsigned long last_reconnect_attempt;
  static bool was_connected;
};

#endif // WIFI_MANAGER_H

