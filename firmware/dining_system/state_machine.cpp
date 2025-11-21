/**
 * state_machine.cpp
 * Implementation of application state machine
 */

#include "state_machine.h"
#include "oled_ui.h"
#include "rfid_reader.h"
#include "keypad_input.h"
#include "ir_presence.h"
#include "camera_module.h"
#include "wifi_manager.h"
#include "api_client.h"
#include "storage_manager.h"
#include "security.h"

// Static member initialization
SystemState StateMachine::current_state = SystemState::IDLE_SLEEP;
TransactionSession StateMachine::current_session;
unsigned long StateMachine::state_start_time = 0;
unsigned long StateMachine::last_activity_time = 0;

void StateMachine::begin() {
  current_state = SystemState::IDLE_SLEEP;
  state_start_time = millis();
  last_activity_time = millis();
  DEBUG_PRINTLN("State Machine: Initialized");
}

void StateMachine::update() {
  // Update last activity time if presence detected
  if (IRPresence::isPresenceDetected()) {
    last_activity_time = millis();
  }
  
  // Check for global timeout
  if (current_state != SystemState::IDLE_SLEEP && 
      current_state != SystemState::SHOW_RESULT &&
      (millis() - last_activity_time > IDLE_TIMEOUT_MS)) {
    DEBUG_PRINTLN("State Machine: Global timeout, returning to idle");
    transitionTo(SystemState::LOG_AND_CLEANUP);
  }
  
  // Handle current state
  switch (current_state) {
    case SystemState::IDLE_SLEEP:
      handleIdleSleep();
      break;
    case SystemState::WAKE_AND_READY:
      handleWakeAndReady();
      break;
    case SystemState::CAPTURE_FACE:
      handleCaptureFace();
      break;
    case SystemState::READ_RFID:
      handleReadRFID();
      break;
    case SystemState::READ_PIN:
      handleReadPIN();
      break;
    case SystemState::SENDING_TO_BACKEND:
      handleSendingToBackend();
      break;
    case SystemState::LOCAL_VERIFICATION:
      handleLocalVerification();
      break;
    case SystemState::SHOW_RESULT:
      handleShowResult();
      break;
    case SystemState::LOG_AND_CLEANUP:
      handleLogAndCleanup();
      break;
    case SystemState::ERROR_STATE:
      handleErrorState();
      break;
  }
}

SystemState StateMachine::getCurrentState() {
  return current_state;
}

void StateMachine::setState(SystemState new_state) {
  transitionTo(new_state);
}

void StateMachine::reset() {
  current_session.reset();
  transitionTo(SystemState::IDLE_SLEEP);
}

void StateMachine::handleIdleSleep() {
  // Check if person is present
  if (IRPresence::isPresenceDetected()) {
    DEBUG_PRINTLN("State: Presence detected, waking up");
    transitionTo(SystemState::WAKE_AND_READY);
    return;
  }
  
  // Enter sleep mode if idle for too long
  if (IRPresence::isIdle(SLEEP_AFTER_IDLE_MS)) {
#if ENABLE_LIGHT_SLEEP || ENABLE_DEEP_SLEEP
    DEBUG_PRINTLN("State: Entering sleep mode");
    OledUI::showMessage("Sleeping...", 0);
    delay(500);
    
    // Deinitialize hardware for sleep
    // HardwareAbstraction::deinitializeForSleep();  // Commented to avoid circular dependency
    
    // Enter light sleep (will wake on IR trigger)
    // esp_light_sleep_start();
    
    // Wake up
    // HardwareAbstraction::wakeFromSleep();
#endif
  }
}

void StateMachine::handleWakeAndReady() {
  // Initialize new session
  current_session.reset();
  current_session.session_id = generateSessionId();
  current_session.timestamp = millis() / 1000;  // Convert to seconds
  
  DEBUG_PRINTLN("State: New session started");
  
  // Show welcome message
  OledUI::clear();
  OledUI::showWelcome();
  
  // Transition to face capture
  transitionTo(SystemState::CAPTURE_FACE);
}

void StateMachine::handleCaptureFace() {
  DEBUG_PRINTLN("State: Capturing face");
  
  OledUI::clear();
  OledUI::showMessage(MSG_LOOK_CAMERA, 0);
  OledUI::showProgress(30, "Capturing...");
  
  // Disable keypad pins (they conflict with camera)
  KeypadInput::disable();
  
  // Capture face image
  uint8_t* image_buffer = nullptr;
  size_t image_size = 0;
  
  bool success = CameraModule::captureFaceImage(&image_buffer, &image_size, 
                                                 FACE_CAPTURE_TIMEOUT_MS);
  
  if (success) {
    DEBUG_PRINTLN("State: Face captured successfully");
    
    // Convert to Base64 if needed for API
    if (!USE_LOCAL_FACE_RECOGNITION) {
      current_session.face_image_base64 = CameraModule::imageToBase64(image_buffer, image_size);
    }
    
    current_session.face_image_buffer = image_buffer;
    current_session.face_image_size = image_size;
    current_session.face_captured = true;
    current_session.factors_collected |= AuthFactor::FACE;
    
    OledUI::showMessage("Face captured!", 2);
    delay(1000);
    
    // Move to RFID reading
    transitionTo(SystemState::READ_RFID);
  } else {
    DEBUG_PRINTLN("State: Face capture failed");
    OledUI::showError("Face capture timeout");
    delay(2000);
    
    // Retry or skip face
    transitionTo(SystemState::READ_RFID);
  }
}

void StateMachine::handleReadRFID() {
  DEBUG_PRINTLN("State: Reading RFID");
  
  OledUI::clear();
  OledUI::showMessage(MSG_TAP_CARD, 0);
  OledUI::showMessage("or press # to skip", 1);
  
  // Enable keypad to detect skip
  KeypadInput::enable();
  
  String rfid_uid;
  unsigned long start_time = millis();
  
  while (millis() - start_time < RFID_READ_TIMEOUT_MS) {
    // Check for RFID card
    if (RFIDReader::isCardPresent()) {
      if (RFIDReader::readCardUID(rfid_uid, 2000)) {
        current_session.rfid_uid = rfid_uid;
        current_session.rfid_read = true;
        current_session.factors_collected |= AuthFactor::RFID;
        
        DEBUG_PRINT("State: RFID captured: ");
        DEBUG_PRINTLN(rfid_uid);
        
        OledUI::showMessage("Card tapped!", 2);
        delay(1000);
        
        // Move to PIN entry or verification
        transitionTo(SystemState::READ_PIN);
        return;
      }
    }
    
    // Check for skip key
    char key = KeypadInput::getKey();
    if (key == '#') {
      DEBUG_PRINTLN("State: RFID skipped");
      OledUI::showMessage("RFID skipped", 2);
      delay(1000);
      transitionTo(SystemState::READ_PIN);
      return;
    }
    
    delay(100);
  }
  
  // Timeout - skip RFID
  DEBUG_PRINTLN("State: RFID timeout");
  transitionTo(SystemState::READ_PIN);
}

void StateMachine::handleReadPIN() {
  DEBUG_PRINTLN("State: Reading PIN");
  
  OledUI::clear();
  OledUI::showMessage(MSG_ENTER_PIN, 0);
  OledUI::showMessage("# to confirm", 1);
  OledUI::showMessage("* to skip", 2);
  
  // Enable keypad
  KeypadInput::enable();
  
  String pin_input;
  bool success = KeypadInput::readInput(pin_input, KEYPAD_INPUT_TIMEOUT_MS);
  
  if (success && pin_input.length() > 0) {
    current_session.keypad_input = pin_input;
    current_session.pin_entered = true;
    current_session.factors_collected |= AuthFactor::PIN;
    
    DEBUG_PRINTLN("State: PIN entered");
    OledUI::showMessage("PIN entered!", 3);
    delay(1000);
  } else {
    DEBUG_PRINTLN("State: PIN skipped or timeout");
  }
  
  // Proceed to verification
  if (WiFiManager::isConnected()) {
    transitionTo(SystemState::SENDING_TO_BACKEND);
  } else {
    transitionTo(SystemState::LOCAL_VERIFICATION);
  }
}

void StateMachine::handleSendingToBackend() {
  DEBUG_PRINTLN("State: Sending to backend");
  
  OledUI::clear();
  OledUI::showProcessing(MSG_PROCESSING);
  
  // Send verification request to API
  bool success = APIClient::sendVerificationRequest(current_session);
  
  if (success) {
    DEBUG_PRINTLN("State: Verification response received");
  } else {
    DEBUG_PRINTLN("State: API request failed, trying offline mode");
    transitionTo(SystemState::LOCAL_VERIFICATION);
    return;
  }
  
  // Show result
  transitionTo(SystemState::SHOW_RESULT);
}

void StateMachine::handleLocalVerification() {
  DEBUG_PRINTLN("State: Local verification (offline mode)");
  
  OledUI::clear();
  OledUI::showMessage(MSG_OFFLINE_MODE, 0);
  OledUI::showProcessing("Verifying locally...");
  
  // Try to find student in local cache
  if (current_session.rfid_read) {
    StudentData cached_student;
    if (StorageManager::getCachedStudent(current_session.rfid_uid, cached_student)) {
      // Verify PIN if entered
      if (current_session.pin_entered) {
        String pin_hash = Security::hashPIN(current_session.keypad_input);
        if (pin_hash == cached_student.pin_hash) {
          current_session.result = VerificationResult::APPROVED;
          current_session.student_name = cached_student.name;
          current_session.student_id = cached_student.student_id;
          current_session.remaining_tokens = cached_student.remaining_tokens;
        } else {
          current_session.result = VerificationResult::DENIED_INVALID_CREDENTIALS;
        }
      } else {
        // Only RFID, assume approved in offline mode
        current_session.result = VerificationResult::APPROVED;
        current_session.student_name = cached_student.name;
        current_session.student_id = cached_student.student_id;
        current_session.remaining_tokens = cached_student.remaining_tokens;
      }
    } else {
      current_session.result = VerificationResult::DENIED_INVALID_CREDENTIALS;
      current_session.result_message = "Not in cache";
    }
  } else {
    current_session.result = VerificationResult::ERROR_SYSTEM;
    current_session.result_message = "Insufficient data";
  }
  
  transitionTo(SystemState::SHOW_RESULT);
}

void StateMachine::handleShowResult() {
  DEBUG_PRINTLN("State: Showing result");
  
  bool success = (current_session.result == VerificationResult::APPROVED);
  
  String result_text = success ? MSG_APPROVED : MSG_DENIED;
  String details = current_session.student_name + "\n" + current_session.result_message;
  
  if (success) {
    details += "\nTokens: " + String(current_session.remaining_tokens);
  }
  
  OledUI::showResult(result_text, details, success);
  
  // Flash indicator
  if (success) {
    digitalWrite(FLASH_LED_PIN, HIGH);
    delay(500);
    digitalWrite(FLASH_LED_PIN, LOW);
  }
  
  // Wait for result display time
  delay(RESULT_DISPLAY_TIME_MS);
  
  // Proceed to cleanup
  transitionTo(SystemState::LOG_AND_CLEANUP);
}

void StateMachine::handleLogAndCleanup() {
  DEBUG_PRINTLN("State: Log and cleanup");
  
  // Log transaction
  current_session.end_time = millis();
  StorageManager::logTransaction(current_session);
  
  // Cleanup
  current_session.reset();
  
  // Return to idle
  transitionTo(SystemState::IDLE_SLEEP);
}

void StateMachine::handleErrorState() {
  DEBUG_PRINTLN("State: Error state");
  
  OledUI::showError(MSG_SYSTEM_ERROR);
  delay(3000);
  
  // Reset
  reset();
}

bool StateMachine::checkTimeout(unsigned long timeout_ms) {
  return (millis() - state_start_time) > timeout_ms;
}

void StateMachine::transitionTo(SystemState new_state) {
  DEBUG_PRINT("State transition: ");
  DEBUG_PRINT((int)current_state);
  DEBUG_PRINT(" -> ");
  DEBUG_PRINTLN((int)new_state);
  
  current_state = new_state;
  state_start_time = millis();
}

