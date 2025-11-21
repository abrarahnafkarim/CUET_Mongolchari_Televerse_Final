# Troubleshooting Guide
## IOTrix 2025 - Tokenless Dining System

This guide helps you diagnose and fix common issues.

---

## Table of Contents

- [Hardware Issues](#hardware-issues)
- [Firmware Issues](#firmware-issues)
- [Backend Issues](#backend-issues)
- [Network Issues](#network-issues)
- [Integration Issues](#integration-issues)
- [Performance Issues](#performance-issues)
- [Debugging Tools](#debugging-tools)

---

## Hardware Issues

### OLED Display Not Working

**Symptoms:**
- Display is blank
- No backlight
- Shows random pixels

**Diagnosis:**
1. Check physical connections (SDA, SCL, VCC, GND)
2. Verify I²C address (use I²C scanner sketch)
3. Check OLED driver type (SSD1306 vs SH1106)

**Solutions:**

```cpp
// Solution 1: Try different I²C address
// In config.h:
#define OLED_ADDRESS    0x3C  // Try 0x3D if 0x3C doesn't work

// Solution 2: Change driver
// In config.h, uncomment the correct driver:
#define OLED_DRIVER_SSD1306  // Most common
// or
#define OLED_DRIVER_SH1106   // Some 1.3" displays

// Solution 3: Test I²C with scanner
```

I²C Scanner Code:
```cpp
#include <Wire.h>

void setup() {
  Serial.begin(115200);
  Wire.begin(14, 15);  // SDA=14, SCL=15
  
  Serial.println("I2C Scanner");
  for(byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found I2C device at 0x");
      Serial.println(addr, HEX);
    }
  }
}
void loop() {}
```

### RFID Reader Not Detecting Cards

**Symptoms:**
- No response when tapping card
- "RFID init failed" in Serial Monitor
- Green LED on module not lighting up

**Diagnosis:**
1. Check SPI connections (MOSI, MISO, SCK, SS, RST)
2. Verify 3.3V power to RFID module (NOT 5V!)
3. Check card frequency (must be 13.56MHz)

**Solutions:**

```cpp
// Solution 1: Verify wiring
MFRC522 Pin → ESP32-CAM Pin
SDA (SS)    → GPIO4
SCK         → GPIO13
MOSI        → GPIO2
MISO        → GPIO12
IRQ         → Not connected
GND         → GND
RST         → GPIO16
3.3V        → 3.3V (NOT 5V!)

// Solution 2: Test RFID independently
#include <SPI.h>
#include <MFRC522.h>

#define SS_PIN 4
#define RST_PIN 16

MFRC522 rfid(SS_PIN, RST_PIN);

void setup() {
  Serial.begin(115200);
  SPI.begin(13, 12, 2, 4);  // SCK, MISO, MOSI, SS
  rfid.PCD_Init();
  
  byte version = rfid.PCD_ReadRegister(rfid.VersionReg);
  Serial.print("MFRC522 version: 0x");
  Serial.println(version, HEX);
  
  if (version == 0x00 || version == 0xFF) {
    Serial.println("ERROR: No MFRC522 detected!");
  } else {
    Serial.println("MFRC522 detected successfully!");
  }
}

void loop() {
  if (rfid.PICC_IsNewCardPresent() && rfid.PICC_ReadCardSerial()) {
    Serial.print("Card UID: ");
    for (byte i = 0; i < rfid.uid.size; i++) {
      Serial.print(rfid.uid.uidByte[i] < 0x10 ? " 0" : " ");
      Serial.print(rfid.uid.uidByte[i], HEX);
    }
    Serial.println();
    rfid.PICC_HaltA();
  }
  delay(100);
}
```

### Camera Initialization Failed

**Symptoms:**
- "Camera init failed" in Serial Monitor
- Error code 0x105 or 0x20001
- Image capture timeout

**Diagnosis:**
1. Check camera ribbon cable connection
2. Verify adequate power supply (min 2A)
3. Check partition scheme selection

**Solutions:**

```
Solution 1: Reconnect Camera Cable
1. Power off ESP32-CAM
2. Gently lift brown latch on camera connector
3. Reinsert ribbon cable (blue side faces away from board)
4. Close latch
5. Power on and test

Solution 2: Partition Scheme
In Arduino IDE:
Tools → Partition Scheme → Huge APP (3MB No OTA)

Solution 3: Power Supply
- Use external 5V 2A power supply
- Do NOT use USB power alone
- Add 100µF capacitor near power input

Solution 4: Reduce Camera Resolution
In config.h:
#define CAMERA_FRAME_SIZE FRAMESIZE_QVGA  // Try smaller size
```

### Keypad Not Responding

**Symptoms:**
- No keys detected
- Serial Monitor shows no key presses
- Random key presses detected

**Diagnosis:**
1. Check all 8 GPIO connections
2. Verify keypad rows vs columns
3. Test for pin conflicts with camera

**Solutions:**

```cpp
// Solution 1: Test keypad independently
#include <Keypad.h>

const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[ROWS] = {1, 3, 33, 27};
byte colPins[COLS] = {26, 25, 23, 22};

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

void setup() {
  Serial.begin(115200);
  Serial.println("Keypad test - press keys");
}

void loop() {
  char key = keypad.getKey();
  if (key) {
    Serial.print("Key pressed: ");
    Serial.println(key);
  }
}

// Solution 2: Avoid pin conflicts
// Read keypad ONLY when camera is not capturing
// In production, use I2C GPIO expander (PCF8574)
```

### IR Sensor Always Triggered or Never Triggered

**Symptoms:**
- System never enters sleep mode
- System never wakes up
- IR sensor LED always on/off

**Diagnosis:**
1. Check IR sensor type (active-low vs active-high)
2. Adjust sensitivity potentiometer
3. Verify 5V power supply

**Solutions:**

```cpp
// Solution 1: Adjust active level
// In config.h:
#define IR_ACTIVE_LOW   true   // Set false if sensor is active-high

// Solution 2: Adjust sensitivity
// Turn potentiometer on IR sensor module
// Clockwise = less sensitive
// Counter-clockwise = more sensitive

// Solution 3: Test sensor output
void setup() {
  pinMode(13, INPUT);
  Serial.begin(115200);
}

void loop() {
  bool state = digitalRead(13);
  Serial.print("IR Sensor: ");
  Serial.println(state ? "HIGH" : "LOW");
  delay(500);
}
```

---

## Firmware Issues

### ESP32-CAM Won't Upload Code

**Symptoms:**
- "Connecting..." stuck forever
- "Failed to connect to ESP32" error
- Upload always fails

**Solutions:**

```
Solution 1: Enter Flash Mode Correctly
1. Connect GPIO0 to GND BEFORE connecting USB
2. Connect USB
3. Press RESET button
4. Start upload
5. Remove GPIO0-GND connection AFTER upload
6. Press RESET

Solution 2: Check FTDI Connections
FTDI TX → ESP32 RX (GPIO3)
FTDI RX → ESP32 TX (GPIO1)
Swap if not working

Solution 3: Try Lower Baud Rate
Tools → Upload Speed → 115200 (instead of 921600)

Solution 4: Different USB Cable
Use cable with data lines (not charge-only cable)

Solution 5: USB Driver
Install CH340 or CP2102 driver for FTDI adapter
```

### Compilation Errors

**Common Errors and Fixes:**

```cpp
// Error: 'OLED_DISPLAY_TYPE' does not name a type
// Fix: Install Adafruit SSD1306 library

// Error: 'MFRC522' does not name a type
// Fix: Install MFRC522 library

// Error: 'Keypad' does not name a type
// Fix: Install Keypad library

// Error: 'StaticJsonDocument' does not name a type
// Fix: Install ArduinoJson library (version 6.x)

// Error: 'esp_camera.h' not found
// Fix: Select correct board (AI Thinker ESP32-CAM)

// Error: Sketch too big
// Fix: Tools → Partition Scheme → Huge APP (3MB)
```

### Runtime Crashes or Reboots

**Symptoms:**
- ESP32 reboots randomly
- "Guru Meditation Error"
- Stack trace in Serial Monitor

**Diagnosis:**
1. Check power supply (must be adequate)
2. Look for memory leaks
3. Check for stack overflow

**Solutions:**

```cpp
// Solution 1: Increase stack size
// In dining_system.ino:
void setup() {
  // Increase task stack if using FreeRTOS tasks
}

// Solution 2: Reduce memory usage
// In config.h:
#define CAMERA_FRAME_SIZE FRAMESIZE_VGA  // Try smaller

// Solution 3: Check heap memory
void loop() {
  if (ESP.getFreeHeap() < 10000) {
    Serial.println("WARNING: Low memory!");
  }
}

// Solution 4: Disable debug output
// In config.h:
#define ENABLE_SERIAL_DEBUG false

// Solution 5: Better power supply
// Use 5V 2A (min) wall adapter
```

### WiFi Connection Issues

**Symptoms:**
- "WiFi not connected" message
- Continuous reconnection attempts
- Connected but no internet

**Solutions:**

```cpp
// Solution 1: Verify credentials
// In config.h:
#define WIFI_SSID "YourActualSSID"      // Check spelling!
#define WIFI_PASSWORD "YourActualPassword"

// Solution 2: Use 2.4GHz WiFi only
// ESP32 does NOT support 5GHz WiFi

// Solution 3: Increase timeout
// In config.h:
#define WIFI_TIMEOUT_MS 30000  // Increase to 30 seconds

// Solution 4: Static IP
// In wifi_manager.cpp, add:
IPAddress local_IP(192, 168, 1, 150);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);
if (!WiFi.config(local_IP, gateway, subnet)) {
  Serial.println("STA Failed to configure");
}

// Solution 5: Check router settings
// Enable DHCP
// Disable AP isolation
// Disable MAC filtering
```

---

## Backend Issues

### Backend Won't Start

**Symptoms:**
- `python main.py` gives error
- "Address already in use"
- Module not found errors

**Solutions:**

```bash
# Solution 1: Check Python version
python --version  # Must be 3.8 or higher

# Solution 2: Activate virtual environment
# Windows:
venv\Scripts\activate
# Linux/Mac:
source venv/bin/activate

# Solution 3: Install requirements
pip install -r requirements.txt

# Solution 4: Port already in use
# Change port in config.py:
PORT = 8001  # Try different port

# Or kill process using port 8000:
# Windows:
netstat -ano | findstr :8000
taskkill /PID <pid> /F
# Linux/Mac:
lsof -i :8000
kill -9 <pid>

# Solution 5: Missing dependencies
pip install --upgrade pip
pip install -r requirements.txt --force-reinstall
```

### Database Errors

**Symptoms:**
- "table does not exist"
- "no such column"
- SQLite errors

**Solutions:**

```bash
# Solution 1: Reinitialize database
cd backend
rm data/dining_system.db
python database/init_db.py

# Solution 2: Check database file permissions
# Make sure data/ directory is writable

# Solution 3: SQLite version
python -c "import sqlite3; print(sqlite3.sqlite_version)"
# Should be 3.8.0 or higher

# Solution 4: Database locked error
# Close any SQLite browser or admin tools
# Check if another backend instance is running
```

### API Endpoint Errors

**Symptoms:**
- 404 Not Found
- 500 Internal Server Error
- JSON decode errors

**Solutions:**

```python
# Solution 1: Check API endpoint spelling
# Correct: /api/verify
# Wrong: /api/verification

# Solution 2: View detailed errors
# In config.py:
DEBUG = True

# Solution 3: Check request format
# Must be valid JSON with correct content-type
curl -X POST http://localhost:8000/api/verify \
  -H "Content-Type: application/json" \
  -d '{"session_id": "test", "timestamp": 1234567890}'

# Solution 4: Check logs
tail -f backend/data/logs/backend.log

# Solution 5: Test with Swagger UI
# Open: http://localhost:8000/docs
# Test endpoints interactively
```

---

## Network Issues

### ESP32 Can't Reach Backend

**Symptoms:**
- "Network error" on OLED
- "Connection refused" in Serial Monitor
- Timeout errors

**Diagnosis:**

```bash
# 1. Verify backend is running
curl http://localhost:8000/health

# 2. Find backend IP address
# Windows:
ipconfig
# Linux/Mac:
ifconfig

# 3. Test from ESP32's perspective
# On same computer, try:
curl http://<backend-ip>:8000/health

# 4. Check firewall
# Windows: Disable Windows Firewall temporarily
# Linux: sudo ufw allow 8000
```

**Solutions:**

```cpp
// Solution 1: Verify IP address
// In config.h:
#define API_SERVER_IP "192.168.1.100"  // Use actual IP, not localhost

// Solution 2: Check port
#define API_SERVER_PORT 8000  // Match backend config.py

// Solution 3: Increase timeout
#define API_TIMEOUT_MS 15000  // 15 seconds

// Solution 4: Test network from ESP32
// Add debug code:
HTTPClient http;
http.begin("http://192.168.1.100:8000/health");
int code = http.GET();
Serial.print("HTTP Status: ");
Serial.println(code);

// Solution 5: Use IP, not hostname
// ESP32 DNS may not work
// Use: http://192.168.1.100:8000
// Not: http://my-server.local:8000
```

### CORS Errors in Browser

**Symptoms:**
- Console shows "CORS policy" error
- Manager dashboard won't load data
- API calls fail from browser

**Solutions:**

```python
# Solution 1: Check CORS configuration
# In backend/config.py:
CORS_ORIGINS = [
    "http://localhost",
    "http://localhost:8000",
    "http://127.0.0.1",
    "http://127.0.0.1:8000",
    "http://192.168.1.100:8000",  # Add your server IP
    "*"  # Allow all (development only)
]

# Solution 2: Restart backend after config change
# CTRL+C to stop
# python main.py to restart

# Solution 3: Clear browser cache
# CTRL+SHIFT+DEL → Clear cache
```

---

## Integration Issues

### Verification Always Fails

**Symptoms:**
- Always gets "DENIED"
- Valid credentials rejected
- No students found

**Diagnosis:**

```bash
# 1. Check if students exist
sqlite3 data/dining_system.db
SELECT * FROM students;

# 2. Check RFID UID format
# Must match exactly (case-insensitive)

# 3. Check PIN hash
# ESP32 uses SHA-256, backend uses bcrypt
# Must use compatible hashing
```

**Solutions:**

```python
# Solution 1: Use compatible PIN hashing
# Backend should accept both bcrypt and SHA-256

# In backend/utils/security.py, add:
def verify_pin_flexible(pin: str, hash_str: str) -> bool:
    # Try bcrypt first
    if verify_password(pin, hash_str):
        return True
    # Try SHA-256 (for ESP32 compatibility)
    if verify_pin_sha256(pin, hash_str):
        return True
    return False

# Solution 2: Check meal slot timing
# In backend/config.py, adjust meal times:
MEAL_SLOTS = {
    "breakfast": {"start": time(6, 0), "end": time(10, 0)},
    "lunch": {"start": time(11, 0), "end": time(15, 0)},
    "dinner": {"start": time(17, 0), "end": time(21, 0)}
}

# Solution 3: Disable minimum factors for testing
# In backend/config.py:
MIN_FACTORS_FOR_APPROVAL = 1  # Temporarily set to 1
```

### Face Recognition Not Working

**Symptoms:**
- Face capture fails
- Face always matches (or never matches)
- "No face detected" errors

**Solutions:**

```cpp
// Solution 1: Increase capture timeout
// In config.h:
#define FACE_CAPTURE_TIMEOUT_MS 15000  // 15 seconds

// Solution 2: Improve lighting
// Add LED illumination near camera
// Avoid backlighting

// Solution 3: Camera settings
// In camera_module.cpp, adjust brightness:
s->set_brightness(s, 1);     // -2 to 2
s->set_ae_level(s, 2);       // -2 to 2

// Solution 4: Placeholder mode
// Face recognition is placeholder in current version
// Set to always approve for testing:
// In backend/api/face_recognition.py
def verify_face(...):
    return True  # Placeholder
```

---

## Performance Issues

### Slow Verification Response

**Symptoms:**
- Verification takes >10 seconds
- System feels sluggish
- Timeouts

**Solutions:**

```cpp
// Solution 1: Reduce image size
// In config.h:
#define CAMERA_FRAME_SIZE FRAMESIZE_QVGA  // 320x240
#define CAMERA_JPEG_QUALITY 20  // Lower quality = faster

// Solution 2: Skip Base64 encoding if not needed
// Only encode if sending face image to API

// Solution 3: Optimize WiFi
// Place ESP32 closer to router
// Use WiFi repeater if needed

// Solution 4: Reduce debug output
#define ENABLE_SERIAL_DEBUG false

// Solution 5: Increase API timeout
#define API_TIMEOUT_MS 10000
```

### High Power Consumption

**Symptoms:**
- ESP32 heats up
- Battery drains quickly
- Power supply inadequate

**Solutions:**

```cpp
// Solution 1: Enable sleep modes
// In config.h:
#define ENABLE_LIGHT_SLEEP true

// Solution 2: Reduce CPU frequency
// In dining_system.ino setup():
setCpuFrequencyMhz(160);  // Default is 240MHz

// Solution 3: Power down components when not in use
// Already implemented in HardwareAbstraction

// Solution 4: Reduce OLED brightness
// Some OLED libraries support contrast setting

// Solution 5: Use better power supply
// 5V 2A minimum
// Consider using battery with LDO regulator
```

---

## Debugging Tools

### Serial Monitor Debug

```cpp
// Enable detailed debugging
#define ENABLE_SERIAL_DEBUG true

// Add custom debug points
DEBUG_PRINTLN("Checkpoint 1: Before camera init");
DEBUG_PRINT("Variable value: ");
DEBUG_PRINTLN(some_variable);

// Monitor memory
Serial.print("Free heap: ");
Serial.println(ESP.getFreeHeap());
```

### Backend Logging

```bash
# View real-time logs
tail -f backend/data/logs/backend.log

# Search for errors
grep "ERROR" backend/data/logs/backend.log

# View recent transactions
sqlite3 backend/data/dining_system.db "SELECT * FROM transactions ORDER BY timestamp DESC LIMIT 10;"
```

### Network Debugging

```bash
# Test API from command line
curl -X POST http://192.168.1.100:8000/api/verify \
  -H "Content-Type: application/json" \
  -d '{"session_id":"test123","timestamp":1234567890,"rfid_uid":"04A1B2C3D4E5"}'

# Check if port is open
telnet 192.168.1.100 8000

# Monitor network traffic
# Use Wireshark to capture HTTP requests
```

### Hardware Testing

```cpp
// Test each component independently:

// 1. OLED Test
display.clearDisplay();
display.setCursor(0,0);
display.println("TEST");
display.display();

// 2. RFID Test
if (rfid.PICC_IsNewCardPresent()) {
  Serial.println("Card detected!");
}

// 3. Camera Test
camera_fb_t* fb = esp_camera_fb_get();
if (fb) {
  Serial.print("Image size: ");
  Serial.println(fb->len);
  esp_camera_fb_return(fb);
}

// 4. WiFi Test
Serial.print("WiFi RSSI: ");
Serial.println(WiFi.RSSI());
```

---

## Getting Help

If you can't resolve your issue:

1. **Check documentation:**
   - README.md
   - SETUP_GUIDE.md
   - API.md

2. **Gather information:**
   - Serial Monitor output
   - Backend logs
   - Error messages
   - Hardware photos

3. **Try minimal configuration:**
   - Disable non-essential features
   - Test each component separately
   - Use sample data

4. **Community resources:**
   - ESP32 forums
   - FastAPI documentation
   - Arduino forums
   - Stack Overflow

---

**Remember:** Most issues are related to:
1. Incorrect wiring (60%)
2. Wrong configuration (25%)
3. Power supply issues (10%)
4. Software bugs (5%)

Always double-check connections first! 🔌

