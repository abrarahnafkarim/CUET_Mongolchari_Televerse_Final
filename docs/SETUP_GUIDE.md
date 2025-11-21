# Complete Setup Guide
## IOTrix 2025 - Tokenless Dining System

This guide will walk you through setting up the complete system from scratch.

---

## Prerequisites

### Hardware
- [ ] ESP32-CAM (AI-Thinker) module
- [ ] 128×96 OLED display (SSD1306)
- [ ] MFRC522 RFID reader module
- [ ] 4×4 matrix keypad
- [ ] IR obstacle sensor
- [ ] FTDI programmer (for ESP32-CAM)
- [ ] Jumper wires
- [ ] Breadboard or custom PCB
- [ ] 5V 2A power supply

### Software
- [ ] Arduino IDE 1.8.19+ or PlatformIO
- [ ] Python 3.8+
- [ ] Git (optional)
- [ ] Text editor (VS Code recommended)

### Network
- [ ] 2.4GHz WiFi network
- [ ] Computer on same network as ESP32-CAM

---

## Part 1: Hardware Assembly

### Step 1: Prepare ESP32-CAM

1. **Inspect the module:**
   - Verify camera ribbon cable is connected
   - Check for any damage

2. **Connect FTDI programmer:**
   ```
   FTDI          ESP32-CAM
   ----          ---------
   5V    ----    5V
   GND   ----    GND
   TX    ----    U0R (GPIO3)
   RX    ----    U0T (GPIO1)
   ```

3. **Enter flash mode:**
   - Connect GPIO0 to GND (use jumper wire)
   - Connect USB to computer
   - **Remove GPIO0-GND jumper after upload!**

### Step 2: Wire OLED Display

```
OLED          ESP32-CAM
----          ---------
VCC   ----    3.3V
GND   ----    GND
SDA   ----    GPIO14
SCL   ----    GPIO15
```

**Test:** Upload a simple OLED test sketch to verify display works.

### Step 3: Wire RFID Reader

```
MFRC522       ESP32-CAM
-------       ---------
3.3V  ----    3.3V
GND   ----    GND
RST   ----    GPIO16
MISO  ----    GPIO12
MOSI  ----    GPIO2
SCK   ----    GPIO13
SDA   ----    GPIO4
```

**Test:** Upload MFRC522 test sketch and scan an RFID card.

### Step 4: Wire IR Sensor

```
IR Sensor     ESP32-CAM
---------     ---------
VCC   ----    5V
GND   ----    GND
OUT   ----    GPIO13
```

**Test:** Wave hand in front of sensor, check output with multimeter or LED.

### Step 5: Wire Matrix Keypad

```
Keypad        ESP32-CAM
------        ---------
R1    ----    GPIO1  (TX)
R2    ----    GPIO3  (RX)
R3    ----    GPIO33
R4    ----    GPIO27
C1    ----    GPIO26
C2    ----    GPIO25
C3    ----    GPIO23
C4    ----    GPIO22
```

**⚠️ Important:** These pins share with camera and Serial. See conflict resolution in code.

### Step 6: Power Supply

- Use 5V 2A adapter
- Connect to ESP32-CAM 5V and GND
- Add 100µF capacitor near power input for stability

### Step 7: Final Assembly

1. Mount all components on hardboard
2. Organize wiring neatly
3. Label components for demo
4. Test continuity of all connections

---

## Part 2: Firmware Setup

### Option A: Arduino IDE

#### 1. Install Arduino IDE

Download from: https://www.arduino.cc/en/software

#### 2. Add ESP32 Board Support

1. Open Arduino IDE
2. Go to **File → Preferences**
3. Add to "Additional Boards Manager URLs":
   ```
   https://dl.espressif.com/dl/package_esp32_index.json
   ```
4. Go to **Tools → Board → Boards Manager**
5. Search "esp32"
6. Install "esp32 by Espressif Systems" (version 2.0.0+)

#### 3. Install Required Libraries

Go to **Sketch → Include Library → Manage Libraries**, then install:

```
1. Adafruit SSD1306 (by Adafruit)
2. Adafruit GFX Library (by Adafruit)
3. MFRC522 (by GithubCommunity)
4. Keypad (by Mark Stanley, Alexander Brevig)
5. ArduinoJson (by Benoit Blanchon) - Version 6.x
```

#### 4. Configure Firmware

1. Open `firmware/dining_system/dining_system.ino`
2. Edit `config.h`:

```cpp
// WiFi credentials
#define WIFI_SSID "YourWiFiName"
#define WIFI_PASSWORD "YourPassword"

// Backend server IP (find using ipconfig/ifconfig on server)
#define API_SERVER_IP "192.168.1.100"  // Change this!
#define API_SERVER_PORT 8000
```

3. Verify pin mappings match your wiring

#### 5. Upload Firmware

1. Connect FTDI programmer
2. **Connect GPIO0 to GND**
3. Select board: **Tools → Board → ESP32 Arduino → AI Thinker ESP32-CAM**
4. Select partition: **Tools → Partition Scheme → Huge APP (3MB No OTA)**
5. Select port: **Tools → Port → [Your COM Port]**
6. Click **Upload** button
7. Wait for "Connecting....." message
8. Press RESET button on ESP32-CAM if stuck
9. Wait for upload to complete
10. **Remove GPIO0-GND connection**
11. Press RESET button

#### 6. Test Firmware

1. Open **Tools → Serial Monitor** (115200 baud)
2. Press RESET on ESP32-CAM
3. You should see:
   ```
   ===================================
   IOTrix 2025 - Dining System
   ===================================
   
   Initializing hardware...
   [OK] Storage initialized
   [OK] OLED initialized
   [OK] IR sensor initialized
   [OK] RFID initialized
   [OK] Camera initialized
   WiFi connecting...
   [OK] WiFi connected
   IP: 192.168.1.xxx
   
   === System Ready ===
   ```

### Option B: PlatformIO (Recommended)

#### 1. Install VS Code + PlatformIO

1. Download VS Code: https://code.visualstudio.com/
2. Install PlatformIO extension
3. Restart VS Code

#### 2. Open Project

1. Open project folder in VS Code
2. PlatformIO should auto-detect configuration

#### 3. Configure

Edit `firmware/dining_system/config.h` as in Arduino IDE method.

#### 4. Build & Upload

```bash
# Build
pio run

# Upload (GPIO0 to GND first!)
pio run --target upload

# Open serial monitor
pio device monitor
```

---

## Part 3: Backend Setup

### Step 1: Install Python

1. Download Python 3.8+ from: https://www.python.org/
2. During installation, check "Add Python to PATH"
3. Verify installation:
   ```bash
   python --version
   ```

### Step 2: Create Virtual Environment

```bash
# Navigate to backend directory
cd backend

# Create virtual environment
python -m venv venv

# Activate virtual environment
# On Windows:
venv\Scripts\activate
# On Linux/Mac:
source venv/bin/activate

# You should see (venv) in your prompt
```

### Step 3: Install Dependencies

```bash
pip install -r requirements.txt
```

This installs:
- FastAPI (web framework)
- Uvicorn (ASGI server)
- SQLAlchemy (ORM)
- bcrypt (password hashing)
- And more...

### Step 4: Initialize Database

```bash
python database/init_db.py
```

When prompted "Create sample data? (y/n):", type `y` and press Enter.

This creates:
- Database tables
- 2 manager accounts
- 5 test students

### Step 5: Start Backend Server

```bash
python main.py
```

You should see:
```
============================================================
IOTrix 2025 - Dining System Backend
============================================================

Initializing database...
Database initialized successfully!

Server starting on http://0.0.0.0:8000
Manager Dashboard: http://0.0.0.0:8000/static/index.html

API Documentation: http://0.0.0.0:8000/docs
============================================================
```

### Step 6: Test Backend

Open browser and navigate to:
```
http://localhost:8000
```

You should see welcome page.

Test API documentation:
```
http://localhost:8000/docs
```

---

## Part 4: Integration Testing

### Test 1: WiFi Connection

1. Check ESP32-CAM Serial Monitor
2. Verify "WiFi connected" message
3. Note the IP address (should match `API_SERVER_IP` in config)

### Test 2: OLED Display

1. ESP32-CAM should show "Waiting for students..." on OLED
2. Wave hand in front of IR sensor
3. OLED should show "Welcome"

### Test 3: RFID Reading

1. Tap RFID card (use one from test students)
2. Check Serial Monitor for UID
3. OLED should show "Card tapped!"

### Test 4: Keypad Input

1. Enter PIN on keypad (e.g., 1111)
2. Press `#` to confirm
3. OLED should show masked PIN

### Test 5: Full Verification

1. Wave hand (IR trigger)
2. Look at camera (face capture)
3. Tap RFID card: `04A1B2C3D4E5` (Alice)
4. Enter PIN: `1111`
5. Press `#`
6. Wait for verification
7. OLED should show "APPROVED" with student name

### Test 6: Manager Dashboard

1. Open browser: `http://<server-ip>:8000/static/index.html`
2. Enter manager PIN: `1234`
3. Click "Login"
4. You should see:
   - Statistics cards
   - Recent transactions table
   - Your test transaction

---

## Part 5: Troubleshooting First Run

### ESP32-CAM Won't Connect to WiFi

**Check:**
1. SSID and password are correct in `config.h`
2. WiFi is 2.4GHz (ESP32 doesn't support 5GHz)
3. Router allows new device connections
4. Try connecting phone to same WiFi to verify

**Fix:**
- Use mobile hotspot for testing
- Check WiFi password for special characters

### Camera Initialization Fails

**Check:**
1. Camera ribbon cable is fully inserted
2. Partition scheme is "Huge APP (3MB)"
3. Power supply is adequate (2A minimum)

**Fix:**
- Reconnect camera cable
- Use external 5V power supply (not USB power)

### OLED Display Blank

**Check:**
1. I²C connections (SDA, SCL)
2. OLED address (try 0x3C and 0x3D in code)
3. OLED driver (SSD1306 vs SH1106)

**Fix:**
```cpp
// In config.h, try changing:
#define OLED_ADDRESS    0x3D  // Try 0x3C or 0x3D
```

### Backend Connection Failed

**Check:**
1. Backend server is running (`python main.py`)
2. Server IP matches `API_SERVER_IP` in ESP32 config
3. Firewall allows port 8000
4. ESP32 and server are on same network

**Fix:**
- Find server IP: `ipconfig` (Windows) or `ifconfig` (Linux/Mac)
- Disable firewall temporarily for testing
- Use `http://` not `https://`

### RFID Not Reading

**Check:**
1. SPI connections (MOSI, MISO, SCK, SS, RST)
2. RFID module has power (LED should be on)
3. Using 13.56MHz card (not 125KHz)

**Fix:**
- Swap MOSI and MISO if backwards
- Try different RFID card
- Check voltage (MFRC522 needs 3.3V, not 5V)

---

## Part 6: Production Deployment

### For Demonstration

1. **Power:** Use wall adapter, not USB
2. **Mounting:** Secure all components to prevent movement
3. **Labeling:** Label front side (student) and back side (manager)
4. **Backup:** Keep backup firmware hex file
5. **Internet:** Use mobile hotspot as backup

### For Actual Deployment

1. **Enclosure:** 3D print or purchase project box
2. **Wiring:** Solder connections (no breadboard)
3. **Power:** Use proper power regulator
4. **Network:** Use dedicated WiFi or Ethernet
5. **Database:** Migrate to PostgreSQL
6. **Security:** 
   - Implement HTTPS
   - Use stronger authentication
   - Enable rate limiting
7. **Face Recognition:** Integrate actual face recognition library
8. **Backup:** Implement database backup system

---

## Part 7: Usage Training

### For Students

1. Approach gate
2. Look at camera
3. Tap RFID card OR enter PIN
4. Wait for result on screen
5. If approved, collect meal
6. If denied, check with manager

### For Managers

1. Access dashboard: `http://<ip>:8000/static/index.html`
2. Login with PIN: `1234`
3. View real-time statistics
4. Check recent transactions
5. Filter by status (Approved/Denied)
6. Refresh to see latest data

### For System Administrators

1. Monitor backend logs: `data/logs/backend.log`
2. Check database: `data/dining_system.db` (use SQLite browser)
3. Review suspicious attempts
4. Perform regular backups
5. Update firmware as needed

---

## Quick Reference Card

### Test Credentials

**Managers:**
- admin / PIN: 1234
- manager / PIN: 5678

**Test Students:**
| Student | RFID | PIN |
|---------|------|-----|
| Alice Johnson | 04A1B2C3D4E5 | 1111 |
| Bob Smith | 04F5E6D7C8B9 | 2222 |
| Charlie Brown | 04112233445566 | 3333 |

### URLs
- Backend: `http://<ip>:8000`
- Dashboard: `http://<ip>:8000/static/index.html`
- API Docs: `http://<ip>:8000/docs`

### Key Files
- Firmware config: `firmware/dining_system/config.h`
- Backend config: `backend/config.py`
- Database: `backend/data/dining_system.db`
- Logs: `backend/data/logs/backend.log`

---

## Next Steps

1. ✅ Complete hardware assembly
2. ✅ Upload firmware
3. ✅ Start backend
4. ✅ Test full workflow
5. ✅ Access manager dashboard
6. 📋 Customize for your use case
7. 📋 Train users
8. 📋 Deploy to production

---

**Congratulations!** Your IOTrix 2025 Tokenless Dining System is now fully operational! 🎉

For support, see:
- [README.md](../README.md)
- [API.md](API.md)
- [TROUBLESHOOTING.md](TROUBLESHOOTING.md)

