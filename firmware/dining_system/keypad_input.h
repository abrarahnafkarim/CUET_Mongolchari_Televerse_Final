/**
 * keypad_input.h
 * Matrix keypad handler for PIN/ID entry
 * Configurable for 4x4 or 4x3 keypads
 */

#ifndef KEYPAD_INPUT_H
#define KEYPAD_INPUT_H

#include <Arduino.h>
#include <Keypad.h>
#include "config.h"

/**
 * Keypad Input Manager
 * Handles non-blocking keypad input with timeout
 */
class KeypadInput {
public:
  /**
   * Initialize keypad
   * @return true if successful
   */
  static bool begin();
  
  /**
   * Read a PIN or ID from keypad
   * @param input_buffer Buffer to store input
   * @param timeout_ms Timeout for input
   * @param min_length Minimum input length
   * @param max_length Maximum input length
   * @return true if input received, false if timeout
   * 
   * User presses '#' to confirm entry
   * User presses '*' to clear/backspace
   */
  static bool readInput(String& input_buffer, 
                       unsigned long timeout_ms = KEYPAD_INPUT_TIMEOUT_MS,
                       int min_length = PIN_MIN_LENGTH,
                       int max_length = PIN_MAX_LENGTH);
  
  /**
   * Non-blocking key check
   * @return Current pressed key or '\0' if none
   */
  static char getKey();
  
  /**
   * Check if keypad is ready
   */
  static bool isReady();
  
  /**
   * Enable keypad (set pins to input mode)
   * Call before using keypad if pins are shared
   */
  static void enable();
  
  /**
   * Disable keypad (set pins to safe state)
   * Call after using keypad if pins are shared
   */
  static void disable();

private:
  static Keypad* keypad;
  static bool initialized;
  static char keys[KEYPAD_ROWS][KEYPAD_COLS];
  static byte row_pins[KEYPAD_ROWS];
  static byte col_pins[KEYPAD_COLS];
};

#endif // KEYPAD_INPUT_H

