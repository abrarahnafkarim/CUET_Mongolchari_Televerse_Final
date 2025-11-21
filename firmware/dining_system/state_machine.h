/**
 * state_machine.h
 * Main application state machine for verification workflow
 */

#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <Arduino.h>
#include "config.h"
#include "types.h"

/**
 * State Machine
 * Manages the verification workflow state transitions
 */
class StateMachine {
public:
  /**
   * Initialize state machine
   */
  static void begin();
  
  /**
   * Update state machine (call in loop)
   */
  static void update();
  
  /**
   * Get current state
   */
  static SystemState getCurrentState();
  
  /**
   * Force state transition
   * @param new_state State to transition to
   */
  static void setState(SystemState new_state);
  
  /**
   * Reset state machine to idle
   */
  static void reset();

private:
  static SystemState current_state;
  static TransactionSession current_session;
  static unsigned long state_start_time;
  static unsigned long last_activity_time;
  
  // State handlers
  static void handleIdleSleep();
  static void handleWakeAndReady();
  static void handleCaptureFace();
  static void handleReadRFID();
  static void handleReadPIN();
  static void handleSendingToBackend();
  static void handleLocalVerification();
  static void handleShowResult();
  static void handleLogAndCleanup();
  static void handleErrorState();
  
  // Helper functions
  static bool checkTimeout(unsigned long timeout_ms);
  static void transitionTo(SystemState new_state);
};

#endif // STATE_MACHINE_H

