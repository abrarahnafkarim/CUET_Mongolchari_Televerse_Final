/**
 * ir_presence.h
 * IR presence sensor for person detection and wake trigger
 */

#ifndef IR_PRESENCE_H
#define IR_PRESENCE_H

#include <Arduino.h>
#include "config.h"

/**
 * IR Presence Sensor Manager
 * Handles person detection and sleep/wake triggers
 */
class IRPresence {
public:
  /**
   * Initialize IR sensor
   */
  static void begin();
  
  /**
   * Check if person is present
   * @return true if person detected
   */
  static bool isPresenceDetected();
  
  /**
   * Wait for presence with timeout
   * @param timeout_ms Timeout in milliseconds
   * @return true if presence detected within timeout
   */
  static bool waitForPresence(unsigned long timeout_ms);
  
  /**
   * Setup as wakeup source for light/deep sleep
   */
  static void setupWakeup();
  
  /**
   * Get last detection time
   * @return Timestamp of last detection
   */
  static unsigned long getLastDetectionTime();
  
  /**
   * Check if sensor has been idle for specified duration
   * @param idle_duration_ms Idle duration threshold
   * @return true if idle for longer than threshold
   */
  static bool isIdle(unsigned long idle_duration_ms);

private:
  static unsigned long last_detection_time;
  static bool last_state;
};

#endif // IR_PRESENCE_H

