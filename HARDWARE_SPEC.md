# IOTrix 2025 - Tokenless Dining System
## Hardware Specifications & Pin Mapping

### Assumed Hardware Modules

| Component | Model/Type | Interface | Notes |
|-----------|------------|-----------|-------|
| **Microcontroller** | ESP32-CAM (AI-Thinker) | - | Built-in camera, Wi-Fi, 4MB Flash |
| **OLED Display** | 128x96 SSD1306/SH1106 | I²C (4-pin) | Configurable driver via compile flag |
| **RFID Reader** | MFRC522 | SPI | 13.56 MHz; abstraction layer for replacement |
| **Keypad** | 4×4 Matrix Keypad | GPIO (8 pins) | Configurable to 4×3 via defines |
| **IR Sensor** | Standard IR obstacle/presence | Digital GPIO | Active-low output assumed |
| **Camera** | OV2640 (built-in ESP32-CAM) | DCMI | Standard AI-Thinker wiring |

---

### ESP32-CAM Pin Mapping

#### Camera Pins (AI-Thinker Module - Fixed)
```
D0   → GPIO5
D1   → GPIO18
D2   → GPIO19
D3   → GPIO21
D4   → GPIO36
D5   → GPIO39
D6   → GPIO34
D7   → GPIO35
XCLK → GPIO0
PCLK → GPIO22
VSYNC → GPIO25
HREF → GPIO23
SDA  → GPIO26
SCL  → GPIO27
PWDN → GPIO32
RESET → -1 (not connected)
```

#### I²C for OLED Display
```
SDA → GPIO14
SCL → GPIO15
```
*Note: ESP32-CAM default I²C pins (21, 22) are used by camera. We use alternate pins.*

#### SPI for RFID (MFRC522)
```
SCK  → GPIO13
MISO → GPIO12
MOSI → GPIO2
SS   → GPIO4
RST  → GPIO16
```

#### Matrix Keypad (4×4)
```
ROW1 → GPIO1  (TXD - safe when not using Serial)
ROW2 → GPIO3  (RXD - safe when not using Serial)
ROW3 → GPIO33
ROW4 → GPIO27 (shared with camera SCL - use carefully)

COL1 → GPIO26 (shared with camera SDA - use carefully)
COL2 → GPIO25 (shared with camera VSYNC - use carefully)
COL3 → GPIO23 (shared with camera HREF - use carefully)
COL4 → GPIO22 (shared with camera PCLK - use carefully)
```
**IMPORTANT:** Keypad shares some pins with camera. In production:
- Option 1: Use I²C keypad module instead
- Option 2: Use different GPIO via I²C GPIO expander
- For prototype: Read keypad only when camera is NOT capturing

#### IR Presence Sensor
```
OUT → GPIO13 (with external pullup/pulldown)
```
*Configured as wakeup source (EXT0). Active-low detection.*

#### Built-in Components
```
Flash LED → GPIO4 (conflicts with RFID SS - use carefully)
Red LED   → GPIO33 (conflicts with Keypad ROW3)
```

---

### Wiring Notes & Conflict Resolution

**Pin Conflict Strategy:**
1. **Camera ↔ Keypad Sharing:**
   - Camera is powered down when not capturing
   - Keypad reading happens in discrete phases
   - Implement careful tri-state management in code

2. **Flash LED ↔ RFID SS:**
   - Flash LED (GPIO4) conflicts with RFID SS pin
   - Solution: Use flash LED only as indicator (brief pulses), disable during RFID read

3. **Serial Debug:**
   - Keypad uses GPIO1/GPIO3 (TX/RX) - disable Serial for production OR reassign keypad rows

**Recommended Production Fixes:**
- Use I²C GPIO expander (PCF8574) for keypad → frees all GPIO
- Use dedicated indicator LED on free GPIO instead of built-in flash
- Alternative: Use ESP32-WROVER with more available GPIO

---

### Power Considerations

- **Active Mode:** ~200-300mA (camera + Wi-Fi + display)
- **Light Sleep:** ~10-20mA (peripherals powered, CPU paused)
- **Deep Sleep:** ~10µA (only RTC + wakeup pin active)

**Sleep Strategy:**
- Use **Light Sleep** for quick wake (~100ms) on IR trigger
- Deep Sleep only for extended inactivity (>5 min)
- Camera and OLED powered down during sleep

---

### Software Module Configuration

```cpp
// config.h definitions
#define OLED_DRIVER SSD1306  // or SH1106
#define KEYPAD_ROWS 4
#define KEYPAD_COLS 4
#define RFID_TYPE_MFRC522 true
#define USE_FACE_RECOGNITION_LOCAL false  // false = use API endpoint
#define ENABLE_DEEP_SLEEP false           // true for production
```

---

### Backend Server Requirements

- **Software Only** - No additional hardware
- Run on laptop/PC connected to same Wi-Fi network
- **Option 1:** Python FastAPI + SQLite (recommended)
- **Option 2:** Node.js Express + SQLite
- Face recognition via:
  - **Local:** OpenCV + face_recognition library
  - **Cloud:** Azure Face API / AWS Rekognition / Custom trained model

