/**
 * types.h
 * Shared data types, enums, and structures for the dining system
 */

#ifndef TYPES_H
#define TYPES_H

#include <Arduino.h>

// ============================================================================
// ENUMERATIONS
// ============================================================================

/**
 * System state machine states
 */
enum class SystemState {
  IDLE_SLEEP,              // Sleeping, waiting for IR trigger
  WAKE_AND_READY,          // Just woke up, initializing hardware
  CAPTURE_FACE,            // Capturing face image
  READ_RFID,               // Waiting for RFID card tap
  READ_PIN,                // Waiting for keypad PIN entry
  SENDING_TO_BACKEND,      // Sending verification request
  LOCAL_VERIFICATION,      // Verifying locally (offline mode)
  SHOW_RESULT,             // Displaying approval/denial result
  LOG_AND_CLEANUP,         // Logging transaction and cleanup
  MANAGER_MODE,            // Manager interface active
  ERROR_STATE              // Error occurred, needs reset
};

/**
 * Verification result
 */
enum class VerificationResult {
  APPROVED,
  DENIED_ALREADY_SERVED,
  DENIED_INVALID_CREDENTIALS,
  DENIED_INACTIVE_ACCOUNT,
  DENIED_INSUFFICIENT_BALANCE,
  DENIED_MULTI_FACTOR_FAIL,
  ERROR_NETWORK,
  ERROR_TIMEOUT,
  ERROR_SYSTEM,
  PENDING
};

/**
 * Authentication factor types
 */
enum class AuthFactor {
  NONE = 0,
  FACE = 1 << 0,      // 0x01
  RFID = 1 << 1,      // 0x02
  PIN  = 1 << 2       // 0x04
};

// Bitwise operators for AuthFactor
inline AuthFactor operator|(AuthFactor a, AuthFactor b) {
  return static_cast<AuthFactor>(static_cast<int>(a) | static_cast<int>(b));
}

inline AuthFactor operator&(AuthFactor a, AuthFactor b) {
  return static_cast<AuthFactor>(static_cast<int>(a) & static_cast<int>(b));
}

inline AuthFactor& operator|=(AuthFactor& a, AuthFactor b) {
  a = a | b;
  return a;
}

inline bool hasAuthFactor(AuthFactor flags, AuthFactor factor) {
  return (static_cast<int>(flags) & static_cast<int>(factor)) != 0;
}

/**
 * Meal slot types
 */
enum class MealSlot {
  BREAKFAST,
  LUNCH,
  DINNER,
  UNKNOWN
};

// ============================================================================
// DATA STRUCTURES
// ============================================================================

/**
 * Student data (for local cache)
 */
struct StudentData {
  String student_id;
  String name;
  String rfid_uid;
  String pin_hash;
  bool is_active;
  int remaining_tokens;
  String plan_type;  // "monthly", "per-meal", "unlimited"
  
  StudentData() : is_active(false), remaining_tokens(0) {}
};

/**
 * Transaction session data
 * Collects all authentication factors during a verification attempt
 */
struct TransactionSession {
  // Identifiers
  String session_id;           // Unique session ID
  unsigned long timestamp;     // Unix timestamp
  
  // Collected factors
  String rfid_uid;             // RFID card UID
  String keypad_input;         // PIN or ID entered via keypad
  uint8_t* face_image_buffer;  // JPEG face image (if captured)
  size_t face_image_size;      // Size of face image
  String face_image_base64;    // Base64 encoded face (for API)
  
  // Factor status
  AuthFactor factors_collected; // Bitmask of collected factors
  bool face_captured;
  bool rfid_read;
  bool pin_entered;
  
  // Result
  VerificationResult result;
  String result_message;
  String student_id;           // Identified student ID
  String student_name;         // Student name
  int remaining_tokens;        // Remaining meal tokens
  
  // Timing
  unsigned long start_time;
  unsigned long end_time;
  
  TransactionSession() {
    face_image_buffer = nullptr;
    face_image_size = 0;
    factors_collected = AuthFactor::NONE;
    face_captured = false;
    rfid_read = false;
    pin_entered = false;
    result = VerificationResult::PENDING;
    remaining_tokens = 0;
    start_time = millis();
    end_time = 0;
  }
  
  ~TransactionSession() {
    if (face_image_buffer != nullptr) {
      free(face_image_buffer);
      face_image_buffer = nullptr;
    }
  }
  
  void reset() {
    rfid_uid = "";
    keypad_input = "";
    face_image_base64 = "";
    if (face_image_buffer != nullptr) {
      free(face_image_buffer);
      face_image_buffer = nullptr;
    }
    face_image_size = 0;
    factors_collected = AuthFactor::NONE;
    face_captured = false;
    rfid_read = false;
    pin_entered = false;
    result = VerificationResult::PENDING;
    result_message = "";
    student_id = "";
    student_name = "";
    remaining_tokens = 0;
    start_time = millis();
    end_time = 0;
  }
};

/**
 * Manager transaction record (for display)
 */
struct TransactionRecord {
  String timestamp;
  String student_id;
  String student_name;
  String result;
  String reason;
  int remaining_tokens;
};

/**
 * System status
 */
struct SystemStatus {
  bool wifi_connected;
  bool camera_ready;
  bool oled_ready;
  bool rfid_ready;
  bool ir_sensor_active;
  bool offline_mode;
  unsigned long uptime_ms;
  int free_heap;
  String ip_address;
  
  SystemStatus() {
    wifi_connected = false;
    camera_ready = false;
    oled_ready = false;
    rfid_ready = false;
    ir_sensor_active = false;
    offline_mode = false;
    uptime_ms = 0;
    free_heap = 0;
  }
};

/**
 * Manager credentials
 */
struct ManagerCredentials {
  String pin;
  String username;
  bool authenticated;
  unsigned long auth_timestamp;
  
  ManagerCredentials() : authenticated(false), auth_timestamp(0) {}
};

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

/**
 * Convert VerificationResult to human-readable string
 */
inline String verificationResultToString(VerificationResult result) {
  switch (result) {
    case VerificationResult::APPROVED:
      return "APPROVED";
    case VerificationResult::DENIED_ALREADY_SERVED:
      return "DENIED: Already served";
    case VerificationResult::DENIED_INVALID_CREDENTIALS:
      return "DENIED: Invalid credentials";
    case VerificationResult::DENIED_INACTIVE_ACCOUNT:
      return "DENIED: Inactive account";
    case VerificationResult::DENIED_INSUFFICIENT_BALANCE:
      return "DENIED: Insufficient balance";
    case VerificationResult::DENIED_MULTI_FACTOR_FAIL:
      return "DENIED: Auth failed";
    case VerificationResult::ERROR_NETWORK:
      return "ERROR: Network";
    case VerificationResult::ERROR_TIMEOUT:
      return "ERROR: Timeout";
    case VerificationResult::ERROR_SYSTEM:
      return "ERROR: System";
    case VerificationResult::PENDING:
      return "PENDING";
    default:
      return "UNKNOWN";
  }
}

/**
 * Get current meal slot based on time
 * Assumes 24-hour format time
 */
inline MealSlot getCurrentMealSlot() {
  // Get current hour (0-23)
  // In production, sync time via NTP
  // For now, use millis() modulo as placeholder
  int hour = (millis() / 3600000) % 24;  // Simplistic; replace with actual RTC
  
  if (hour >= 6 && hour < 10) {
    return MealSlot::BREAKFAST;
  } else if (hour >= 11 && hour < 15) {
    return MealSlot::LUNCH;
  } else if (hour >= 17 && hour < 21) {
    return MealSlot::DINNER;
  } else {
    return MealSlot::UNKNOWN;
  }
}

/**
 * Generate unique session ID
 */
inline String generateSessionId() {
  return String(millis()) + "_" + String(random(10000, 99999));
}

#endif // TYPES_H

