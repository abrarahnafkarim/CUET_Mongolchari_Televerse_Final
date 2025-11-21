/**
 * ir_presence.cpp
 * Implementation of IR presence sensor
 */

#include "ir_presence.h"

// Static member initialization
unsigned long IRPresence::last_detection_time = 0;
bool IRPresence::last_state = false;

void IRPresence::begin() {
  pinMode(IR_SENSOR_PIN, INPUT);
  
  // Read initial state
  last_state = digitalRead(IR_SENSOR_PIN);
  if (IR_ACTIVE_LOW) {
    last_state = !last_state;
  }
  
  last_detection_time = millis();
  
  DEBUG_PRINTLN("IR Sensor: Initialized");
}

bool IRPresence::isPresenceDetected() {
  bool current_state = digitalRead(IR_SENSOR_PIN);
  
  // Handle active-low sensors
  if (IR_ACTIVE_LOW) {
    current_state = !current_state;
  }
  
  // Update last detection time if presence detected
  if (current_state) {
    if (!last_state) {
      DEBUG_PRINTLN("IR Sensor: Presence detected");
    }
    last_detection_time = millis();
  }
  
  last_state = current_state;
  return current_state;
}

bool IRPresence::waitForPresence(unsigned long timeout_ms) {
  unsigned long start_time = millis();
  
  DEBUG_PRINTLN("IR Sensor: Waiting for presence...");
  
  while (millis() - start_time < timeout_ms) {
    if (isPresenceDetected()) {
      return true;
    }
    delay(50);
  }
  
  DEBUG_PRINTLN("IR Sensor: Timeout");
  return false;
}

void IRPresence::setupWakeup() {
  // Configure IR sensor pin as external wakeup source
  // For light sleep, use GPIO wakeup
  // For deep sleep, use ext0 or ext1 wakeup
  
#if ENABLE_LIGHT_SLEEP
  // Light sleep: GPIO wakeup
  gpio_wakeup_enable((gpio_num_t)IR_SENSOR_PIN, 
                     IR_ACTIVE_LOW ? GPIO_INTR_LOW_LEVEL : GPIO_INTR_HIGH_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  DEBUG_PRINTLN("IR Sensor: Configured as light sleep wakeup source");
#endif

#if ENABLE_DEEP_SLEEP
  // Deep sleep: ext0 wakeup (single GPIO)
  esp_sleep_enable_ext0_wakeup((gpio_num_t)IR_SENSOR_PIN, IR_ACTIVE_LOW ? 0 : 1);
  DEBUG_PRINTLN("IR Sensor: Configured as deep sleep wakeup source");
#endif
}

unsigned long IRPresence::getLastDetectionTime() {
  return last_detection_time;
}

bool IRPresence::isIdle(unsigned long idle_duration_ms) {
  return (millis() - last_detection_time) > idle_duration_ms;
}

