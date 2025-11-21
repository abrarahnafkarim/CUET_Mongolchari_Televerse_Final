/**
 * hardware_abstraction.h
 * Hardware abstraction layer for unified initialization and power management
 */

#ifndef HARDWARE_ABSTRACTION_H
#define HARDWARE_ABSTRACTION_H

#include <Arduino.h>
#include "config.h"
#include "types.h"

/**
 * Hardware Abstraction Layer (HAL)
 * Provides unified interface for all hardware peripherals
 */
class HardwareAbstraction {
public:
  /**
   * Initialize all hardware peripherals
   * @return true if all critical hardware initialized successfully
   */
  static bool initializeAll();
  
  /**
   * Deinitialize hardware for low power mode
   */
  static void deinitializeForSleep();
  
  /**
   * Wake up hardware from sleep mode
   */
  static void wakeFromSleep();
  
  /**
   * Get system status
   */
  static SystemStatus getSystemStatus();
  
  /**
   * Flash indicator LED
   * @param times Number of flashes
   * @param duration_ms Duration of each flash
   */
  static void flashIndicator(int times, int duration_ms);
  
  /**
   * Check if system is ready for operation
   */
  static bool isSystemReady();
  
private:
  static bool camera_initialized;
  static bool oled_initialized;
  static bool rfid_initialized;
  static bool wifi_initialized;
};

#endif // HARDWARE_ABSTRACTION_H

