/**
 * keypad_input.cpp
 * Implementation of keypad input manager
 */

#include "keypad_input.h"
#include "oled_ui.h"

// Static member initialization
Keypad* KeypadInput::keypad = nullptr;
bool KeypadInput::initialized = false;

// Keypad layout
char KeypadInput::keys[KEYPAD_ROWS][KEYPAD_COLS] = KEYPAD_LAYOUT;

// Pin arrays
byte KeypadInput::row_pins[KEYPAD_ROWS] = {
  KEYPAD_ROW1_PIN, KEYPAD_ROW2_PIN, KEYPAD_ROW3_PIN, KEYPAD_ROW4_PIN
};

byte KeypadInput::col_pins[KEYPAD_COLS] = {
  KEYPAD_COL1_PIN, KEYPAD_COL2_PIN, KEYPAD_COL3_PIN, KEYPAD_COL4_PIN
};

bool KeypadInput::begin() {
  // Create keypad instance
  keypad = new Keypad(makeKeymap(keys), row_pins, col_pins, KEYPAD_ROWS, KEYPAD_COLS);
  
  if (keypad == nullptr) {
    DEBUG_PRINTLN("Keypad: Failed to create instance");
    return false;
  }
  
  initialized = true;
  DEBUG_PRINTLN("Keypad: Initialized");
  return true;
}

bool KeypadInput::readInput(String& input_buffer, unsigned long timeout_ms, 
                            int min_length, int max_length) {
  if (!initialized || keypad == nullptr) {
    DEBUG_PRINTLN("Keypad: Not initialized");
    return false;
  }
  
  input_buffer = "";
  unsigned long start_time = millis();
  bool input_complete = false;
  
  DEBUG_PRINTLN("Keypad: Waiting for input...");
  
  while (!input_complete && (millis() - start_time < timeout_ms)) {
    char key = keypad->getKey();
    
    if (key) {
      DEBUG_PRINT("Keypad: Key pressed: ");
      DEBUG_PRINTLN(key);
      
      if (key == '#') {
        // Confirm entry
        if (input_buffer.length() >= min_length) {
          input_complete = true;
          DEBUG_PRINTLN("Keypad: Input confirmed");
        } else {
          DEBUG_PRINTLN("Keypad: Input too short");
          // Show error on OLED
          OledUI::showMessage("Too short! Try again", 3);
          delay(1000);
          OledUI::showMessage(MSG_ENTER_PIN, 0);
        }
      } else if (key == '*') {
        // Backspace/clear
        if (input_buffer.length() > 0) {
          input_buffer.remove(input_buffer.length() - 1);
          DEBUG_PRINTLN("Keypad: Backspace");
        }
        
        // Update display
        String masked = "";
        for (int i = 0; i < input_buffer.length(); i++) {
          masked += "*";
        }
        OledUI::showMessage("PIN: " + masked, 1);
      } else if (key >= '0' && key <= '9') {
        // Numeric key
        if (input_buffer.length() < max_length) {
          input_buffer += key;
          
          // Update display with masked input
          String masked = "";
          for (int i = 0; i < input_buffer.length(); i++) {
            masked += "*";
          }
          OledUI::showMessage("PIN: " + masked, 1);
        } else {
          DEBUG_PRINTLN("Keypad: Max length reached");
        }
      } else {
        // Letter keys (A, B, C, D) - can be used for special functions
        DEBUG_PRINT("Keypad: Special key: ");
        DEBUG_PRINTLN(key);
        
        // For now, treat as regular input
        if (input_buffer.length() < max_length) {
          input_buffer += key;
        }
      }
      
      // Reset timeout on any key press
      start_time = millis();
    }
    
    delay(10);  // Small delay for debouncing
  }
  
  if (!input_complete) {
    DEBUG_PRINTLN("Keypad: Timeout");
    return false;
  }
  
  return true;
}

char KeypadInput::getKey() {
  if (!initialized || keypad == nullptr) {
    return '\0';
  }
  
  return keypad->getKey();
}

bool KeypadInput::isReady() {
  return initialized && (keypad != nullptr);
}

void KeypadInput::enable() {
  if (!initialized) return;
  
  // Set row pins as outputs
  for (int i = 0; i < KEYPAD_ROWS; i++) {
    pinMode(row_pins[i], OUTPUT);
    digitalWrite(row_pins[i], HIGH);
  }
  
  // Set column pins as inputs with pullups
  for (int i = 0; i < KEYPAD_COLS; i++) {
    pinMode(col_pins[i], INPUT_PULLUP);
  }
  
  DEBUG_PRINTLN("Keypad: Enabled");
}

void KeypadInput::disable() {
  if (!initialized) return;
  
  // Set all pins to input mode (high impedance)
  for (int i = 0; i < KEYPAD_ROWS; i++) {
    pinMode(row_pins[i], INPUT);
  }
  
  for (int i = 0; i < KEYPAD_COLS; i++) {
    pinMode(col_pins[i], INPUT);
  }
  
  DEBUG_PRINTLN("Keypad: Disabled");
}

