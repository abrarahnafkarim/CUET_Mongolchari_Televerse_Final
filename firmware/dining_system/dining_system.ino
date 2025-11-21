/**
 * dining_system.ino
 * IOTrix 2025 - Tokenless Dining Management System
 * 
 * Main entry point for ESP32-CAM dining verification system
 * 
 * HARDWARE REQUIRED:
 * - ESP32-CAM (AI-Thinker)
 * - 128x64 OLED Display (SSD1306/SH1106, I2C)
 * - MFRC522 RFID Reader (SPI)
 * - 4x4 Matrix Keypad
 * - IR Presence Sensor
 * 
 * WIRING:
 * See HARDWARE_SPEC.md for complete pin mapping
 * 
 * SETUP:
 * 1. Edit config.h with your WiFi credentials and backend server IP
 * 2. Install required libraries (see libraries.txt)
 * 3. Select "AI Thinker ESP32-CAM" board
 * 4. Upload via FTDI (GPIO0 to GND for flash mode)
 * 
 * OPERATION:
 * - Front Side (Student): Face capture, RFID tap, PIN entry
 * - Back Side (Manager): Local OLED menu or web interface
 * 
 * STATE MACHINE FLOW:
 * IDLE_SLEEP -> WAKE_AND_READY -> CAPTURE_FACE -> READ_RFID -> 
 * READ_PIN -> SENDING_TO_BACKEND -> SHOW_RESULT -> LOG_AND_CLEANUP -> IDLE_SLEEP
 * 
 * AUTHOR: IOTrix 2025 Team
 * DATE: November 2025
 */

#include "config.h"
#include "types.h"
#include "hardware_abstraction.h"
#include "oled_ui.h"
#include "rfid_reader.h"
#include "keypad_input.h"
#include "ir_presence.h"
#include "camera_module.h"
#include "wifi_manager.h"
#include "api_client.h"
#include "storage_manager.h"
#include "security.h"
#include "state_machine.h"
#include "manager_interface.h"

// ============================================================================
// GLOBAL VARIABLES
// ============================================================================

bool system_ready = false;
unsigned long last_update_time = 0;

// ============================================================================
// ARDUINO SETUP
// ============================================================================

void setup() {
  // Initialize Serial for debugging
#if ENABLE_SERIAL_DEBUG
  Serial.begin(115200);
  delay(500);
  Serial.println("\n\n=================================");
  Serial.println("IOTrix 2025 - Dining System");
  Serial.println("=================================\n");
#endif

  DEBUG_PRINTLN("Initializing system...");
  
  // Initialize random seed
  randomSeed(analogRead(0));
  
  // Initialize all hardware peripherals
  system_ready = HardwareAbstraction::initializeAll();
  
  if (!system_ready) {
    DEBUG_PRINTLN("ERROR: Hardware initialization failed!");
    OledUI::showError("Init failed!");
    
    // Halt system
    while (true) {
      delay(1000);
    }
  }
  
  DEBUG_PRINTLN("Hardware initialized successfully");
  
  // Initialize state machine
  StateMachine::begin();
  
  // Show ready message
  OledUI::clear();
  OledUI::showMessage(MSG_WELCOME, 0);
  OledUI::showMessage("System Ready", 2);
  delay(2000);
  
  OledUI::clear();
  OledUI::showMessage("Waiting for", 0);
  OledUI::showMessage("students...", 1);
  
  DEBUG_PRINTLN("\n=== System Ready ===\n");
  DEBUG_PRINTLN("Waiting for presence detection...");
  
  last_update_time = millis();
}

// ============================================================================
// ARDUINO MAIN LOOP
// ============================================================================

void loop() {
  unsigned long current_time = millis();
  
  // Update WiFi manager (handles reconnection)
  if (current_time - last_update_time > 1000) {
    WiFiManager::update();
    last_update_time = current_time;
  }
  
  // Check for manager mode trigger
  // Press 'D' key 3 times rapidly on keypad to enter manager mode
  static int manager_trigger_count = 0;
  static unsigned long last_d_press = 0;
  
  char key = KeypadInput::getKey();
  if (key == 'D') {
    if (millis() - last_d_press < 1000) {
      manager_trigger_count++;
    } else {
      manager_trigger_count = 1;
    }
    last_d_press = millis();
    
    if (manager_trigger_count >= 3) {
      DEBUG_PRINTLN("Manager mode triggered");
      manager_trigger_count = 0;
      ManagerInterface::enterManagerMode();
      
      // Stay in manager mode until exit
      while (ManagerInterface::update()) {
        delay(10);
      }
      
      ManagerInterface::exit();
      
      // Return to normal operation
      StateMachine::reset();
      OledUI::clear();
      OledUI::showMessage("Waiting for", 0);
      OledUI::showMessage("students...", 1);
    }
  }
  
  // Update state machine (main verification workflow)
  StateMachine::update();
  
  // Small delay to prevent busy-waiting
  delay(10);
}

