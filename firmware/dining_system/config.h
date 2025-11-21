/**
 * config.h
 * Configuration file for IOTrix 2025 Tokenless Dining System
 * 
 * IMPORTANT: Edit this file before compilation
 * - Set WiFi credentials
 * - Set backend API endpoint
 * - Adjust pin mappings if hardware differs
 */

#ifndef CONFIG_H
#define CONFIG_H

// ============================================================================
// WIFI CONFIGURATION
// ============================================================================
#define WIFI_SSID "YourWiFiSSID"           // Change to your WiFi name
#define WIFI_PASSWORD "YourWiFiPassword"   // Change to your WiFi password
#define WIFI_TIMEOUT_MS 15000              // WiFi connection timeout
#define WIFI_RECONNECT_INTERVAL_MS 30000   // Reconnect attempt interval

// ============================================================================
// BACKEND API CONFIGURATION
// ============================================================================
#define API_SERVER_IP "192.168.1.100"      // Backend server IP address
#define API_SERVER_PORT 8000               // Backend server port
#define API_BASE_URL "http://" API_SERVER_IP ":" String(API_SERVER_PORT)
#define API_TIMEOUT_MS 10000               // API request timeout

// API Endpoints
#define API_ENDPOINT_VERIFY "/api/verify"
#define API_ENDPOINT_ENROLL "/api/enroll-student"
#define API_ENDPOINT_MANAGER_LOGIN "/api/manager-login"
#define API_ENDPOINT_TRANSACTIONS "/api/transactions/recent"

// ============================================================================
// HARDWARE PIN MAPPINGS - ESP32-CAM (AI-Thinker)
// ============================================================================

// --- CAMERA PINS (Fixed for AI-Thinker ESP32-CAM) ---
#define CAM_PIN_PWDN    32
#define CAM_PIN_RESET   -1  // Not connected
#define CAM_PIN_XCLK    0
#define CAM_PIN_SIOD    26  // SDA
#define CAM_PIN_SIOC    27  // SCL
#define CAM_PIN_D7      35
#define CAM_PIN_D6      34
#define CAM_PIN_D5      39
#define CAM_PIN_D4      36
#define CAM_PIN_D3      21
#define CAM_PIN_D2      19
#define CAM_PIN_D1      18
#define CAM_PIN_D0      5
#define CAM_PIN_VSYNC   25
#define CAM_PIN_HREF    23
#define CAM_PIN_PCLK    22

// --- I2C FOR OLED DISPLAY ---
// Note: Using alternate I2C pins as GPIO 21,22 are used by camera
#define OLED_SDA_PIN    14
#define OLED_SCL_PIN    15
#define OLED_WIDTH      128
#define OLED_HEIGHT     64   // Change to 96 if your display is 128x96
#define OLED_ADDRESS    0x3C // I2C address (0x3C or 0x3D)
#define OLED_DRIVER_SSD1306  // Options: OLED_DRIVER_SSD1306 or OLED_DRIVER_SH1106

// --- SPI FOR RFID (MFRC522) ---
// Warning: GPIO4 conflicts with built-in flash LED
#define RFID_SCK_PIN    13
#define RFID_MISO_PIN   12
#define RFID_MOSI_PIN   2
#define RFID_SS_PIN     4
#define RFID_RST_PIN    16

// --- MATRIX KEYPAD (4x4) ---
// WARNING: These pins share with camera and Serial
// Read keypad only when camera is not active
#define KEYPAD_ROWS 4
#define KEYPAD_COLS 4

// Row pins
#define KEYPAD_ROW1_PIN 1   // TX - disable Serial if using this
#define KEYPAD_ROW2_PIN 3   // RX - disable Serial if using this
#define KEYPAD_ROW3_PIN 33
#define KEYPAD_ROW4_PIN 27  // Shared with camera SCL

// Column pins (shared with camera - use carefully)
#define KEYPAD_COL1_PIN 26  // Shared with camera SDA
#define KEYPAD_COL2_PIN 25  // Shared with camera VSYNC
#define KEYPAD_COL3_PIN 23  // Shared with camera HREF
#define KEYPAD_COL4_PIN 22  // Shared with camera PCLK

// Keypad layout (standard 4x4)
#define KEYPAD_LAYOUT { \
  {'1', '2', '3', 'A'}, \
  {'4', '5', '6', 'B'}, \
  {'7', '8', '9', 'C'}, \
  {'*', '0', '#', 'D'}  \
}

// --- IR PRESENCE SENSOR ---
#define IR_SENSOR_PIN   13  // Wake-capable GPIO
#define IR_ACTIVE_LOW   true // Set false if sensor outputs HIGH when person detected

// --- BUILT-IN COMPONENTS ---
#define FLASH_LED_PIN   4   // Built-in flash LED (conflicts with RFID SS)
#define STATUS_LED_PIN  33  // Red LED (conflicts with keypad)

// ============================================================================
// SYSTEM TIMING CONFIGURATION
// ============================================================================
#define IDLE_TIMEOUT_MS          20000  // Return to idle after 20s of inactivity
#define FACE_CAPTURE_TIMEOUT_MS  10000  // Max time to capture face
#define RFID_READ_TIMEOUT_MS     8000   // Max time to wait for RFID tap
#define KEYPAD_INPUT_TIMEOUT_MS  15000  // Max time to enter PIN
#define RESULT_DISPLAY_TIME_MS   5000   // Show result for 5 seconds

#define SLEEP_AFTER_IDLE_MS      30000  // Enter sleep after 30s of no presence
#define ENABLE_LIGHT_SLEEP       true   // Use light sleep for power saving
#define ENABLE_DEEP_SLEEP        false  // Deep sleep (slower wake, more savings)

// ============================================================================
// CAMERA CONFIGURATION
// ============================================================================
#define CAMERA_FRAME_SIZE        FRAMESIZE_VGA  // VGA (640x480)
#define CAMERA_JPEG_QUALITY      10             // 0-63, lower = better quality
#define CAMERA_FB_COUNT          1              // Frame buffer count

// Face recognition mode
#define USE_LOCAL_FACE_RECOGNITION false  // true = ESP-WHO, false = send to API

// ============================================================================
// SECURITY CONFIGURATION
// ============================================================================
#define PIN_MIN_LENGTH           4     // Minimum PIN length
#define PIN_MAX_LENGTH           8     // Maximum PIN length
#define ENABLE_SERIAL_DEBUG      true  // Enable debug output (disable in production)
#define HASH_ITERATIONS          1000  // SHA-256 iterations for PIN hashing

// ============================================================================
// MULTI-FACTOR AUTHENTICATION POLICY
// ============================================================================
#define REQUIRE_FACE             true   // Face recognition required
#define REQUIRE_RFID             false  // RFID required (false = optional)
#define REQUIRE_PIN              false  // PIN required (false = optional)
#define MIN_FACTORS_REQUIRED     2      // At least 2 factors must match

// ============================================================================
// OFFLINE MODE CONFIGURATION
// ============================================================================
#define ENABLE_OFFLINE_MODE      true   // Allow offline verification
#define OFFLINE_CACHE_SIZE       50     // Number of students in cache
#define SYNC_LOGS_ON_RECONNECT   true   // Upload cached logs when WiFi returns

// ============================================================================
// MANAGER INTERFACE CONFIGURATION
// ============================================================================
#define MANAGER_PIN_TRIGGER      "##"   // Type "##" to enter manager mode
#define MANAGER_DEFAULT_PIN      "1234" // Default manager PIN (change after setup)
#define MAX_TRANSACTIONS_DISPLAY 10     // Show last N transactions on OLED

// ============================================================================
// STORAGE CONFIGURATION
// ============================================================================
#define USE_SPIFFS               true   // Use SPIFFS for storage
#define LOG_FILE_PATH            "/transaction_log.txt"
#define CACHE_FILE_PATH          "/student_cache.json"
#define MAX_LOG_SIZE_KB          512    // Max log file size before rotation

// ============================================================================
// DISPLAY MESSAGES (Customize for language/brevity)
// ============================================================================
#define MSG_WELCOME              "Welcome!"
#define MSG_LOOK_CAMERA          "Look at camera"
#define MSG_TAP_CARD             "Tap card"
#define MSG_ENTER_PIN            "Enter PIN"
#define MSG_PROCESSING           "Processing..."
#define MSG_APPROVED             "APPROVED"
#define MSG_DENIED               "DENIED"
#define MSG_ALREADY_SERVED       "Already served"
#define MSG_INVALID_CRED         "Invalid credentials"
#define MSG_NETWORK_ERROR        "Network error"
#define MSG_SYSTEM_ERROR         "System error"
#define MSG_OFFLINE_MODE         "Offline mode"
#define MSG_MANAGER_MODE         "Manager Mode"

// ============================================================================
// DEBUGGING
// ============================================================================
#if ENABLE_SERIAL_DEBUG
  #define DEBUG_PRINT(x)    Serial.print(x)
  #define DEBUG_PRINTLN(x)  Serial.println(x)
  #define DEBUG_PRINTF(...) Serial.printf(__VA_ARGS__)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
  #define DEBUG_PRINTF(...)
#endif

#endif // CONFIG_H

