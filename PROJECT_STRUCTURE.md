# Project Structure

```
ETE_Final_Round/
│
├── README.md                          # Project overview and setup instructions
├── HARDWARE_SPEC.md                   # Pin mapping and hardware details
├── PROJECT_STRUCTURE.md               # This file
│
├── firmware/                          # ESP32-CAM Arduino firmware
│   ├── dining_system/                 # Main Arduino sketch folder
│   │   ├── dining_system.ino          # Main entry point (setup + loop)
│   │   │
│   │   ├── config.h                   # Pin mappings, WiFi credentials, constants
│   │   ├── types.h                    # Shared data structures and enums
│   │   │
│   │   ├── hardware_abstraction.h     # Hardware interface abstractions
│   │   ├── hardware_abstraction.cpp
│   │   │
│   │   ├── oled_ui.h                  # OLED display manager
│   │   ├── oled_ui.cpp
│   │   │
│   │   ├── rfid_reader.h              # RFID module wrapper
│   │   ├── rfid_reader.cpp
│   │   │
│   │   ├── keypad_input.h             # Matrix keypad handler
│   │   ├── keypad_input.cpp
│   │   │
│   │   ├── ir_presence.h              # IR sensor & wake management
│   │   ├── ir_presence.cpp
│   │   │
│   │   ├── camera_module.h            # Camera capture & face stub
│   │   ├── camera_module.cpp
│   │   │
│   │   ├── wifi_manager.h             # WiFi connection & reconnection
│   │   ├── wifi_manager.cpp
│   │   │
│   │   ├── api_client.h               # HTTP REST API client
│   │   ├── api_client.cpp
│   │   │
│   │   ├── storage_manager.h          # SPIFFS/LittleFS for local logs
│   │   ├── storage_manager.cpp
│   │   │
│   │   ├── state_machine.h            # Main application state machine
│   │   ├── state_machine.cpp
│   │   │
│   │   ├── manager_interface.h        # Manager dashboard logic
│   │   ├── manager_interface.cpp
│   │   │
│   │   └── security.h                 # PIN hashing utilities
│   │       security.cpp
│   │
│   └── libraries.txt                  # Required Arduino libraries list
│
├── backend/                           # Python FastAPI backend server
│   ├── main.py                        # FastAPI application entry point
│   ├── requirements.txt               # Python dependencies
│   ├── config.py                      # Server configuration
│   │
│   ├── database/
│   │   ├── __init__.py
│   │   ├── models.py                  # SQLAlchemy models
│   │   ├── database.py                # Database connection
│   │   └── init_db.py                 # Database initialization script
│   │
│   ├── api/
│   │   ├── __init__.py
│   │   ├── verify.py                  # POST /api/verify endpoint
│   │   ├── enrollment.py              # POST /api/enroll-student
│   │   ├── manager.py                 # Manager auth & transactions
│   │   └── face_recognition.py        # Face recognition subsystem
│   │
│   ├── utils/
│   │   ├── __init__.py
│   │   ├── security.py                # Password hashing, validation
│   │   ├── meal_slots.py              # Meal time window logic
│   │   └── logging_helper.py          # Transaction logging
│   │
│   └── static/                        # Manager web UI static files
│       ├── index.html
│       ├── styles.css
│       └── app.js
│
├── docs/                              # Additional documentation
│   ├── API.md                         # API endpoint documentation
│   ├── SETUP_GUIDE.md                 # Step-by-step setup instructions
│   └── TROUBLESHOOTING.md             # Common issues and solutions
│
└── data/                              # Runtime data (gitignored)
    ├── dining_system.db               # SQLite database
    ├── logs/                          # Transaction logs
    └── face_images/                   # Enrolled face images (if local recognition)
```

---

## Module Responsibilities

### Firmware Modules

| Module | Responsibility |
|--------|---------------|
| **dining_system.ino** | Arduino setup() and loop(), initialization orchestration |
| **config.h** | All pin definitions, WiFi credentials, timeouts, constants |
| **types.h** | Shared enums (State, Result), structs (Transaction, StudentData) |
| **hardware_abstraction** | Unified init/deinit for all hardware peripherals |
| **oled_ui** | Display messages, progress bars, icons on OLED |
| **rfid_reader** | Read RFID UID via MFRC522; abstraction for easy swap |
| **keypad_input** | Non-blocking keypad reading with timeout |
| **ir_presence** | Detect person presence, trigger wake from sleep |
| **camera_module** | Capture JPEG image, interface to face recognition |
| **wifi_manager** | Connect to WiFi, handle reconnection, monitor status |
| **api_client** | HTTP POST/GET to backend, JSON serialization |
| **storage_manager** | Store/retrieve logs and cache in SPIFFS |
| **state_machine** | Core business logic state machine (IDLE → VERIFY → RESULT) |
| **manager_interface** | Handle manager PIN, show recent transactions on OLED |
| **security** | SHA-256 PIN hashing, credential validation |

### Backend Modules

| Module | Responsibility |
|--------|---------------|
| **main.py** | FastAPI app, CORS, route registration, static file serving |
| **config.py** | Server port, database path, face API keys, meal time windows |
| **models.py** | SQLAlchemy ORM models (Student, Transaction, Manager) |
| **database.py** | Database session management |
| **verify.py** | Core verification logic endpoint |
| **enrollment.py** | Student enrollment endpoint |
| **manager.py** | Manager login, transaction list, manual overrides |
| **face_recognition.py** | Face matching (local OpenCV or cloud API) |
| **security.py** | Bcrypt password hashing for backend |
| **meal_slots.py** | Check current meal slot, prevent double serving |
| **logging_helper.py** | Structured logging of all attempts |

---

## Compilation & Deployment

### Firmware (Arduino IDE / PlatformIO)

**Arduino IDE:**
1. Install ESP32 board support: `https://dl.espressif.com/dl/package_esp32_index.json`
2. Install required libraries (see `firmware/libraries.txt`)
3. Open `firmware/dining_system/dining_system.ino`
4. Edit `config.h` with your WiFi credentials and backend IP
5. Select **Board:** "AI Thinker ESP32-CAM"
6. Upload via FTDI (GPIO0 to GND for flash mode)

**PlatformIO** (recommended for better dependency management):
```ini
[env:esp32cam]
platform = espressif32
board = esp32cam
framework = arduino
monitor_speed = 115200
lib_deps = 
    adafruit/Adafruit SSD1306
    adafruit/Adafruit GFX Library
    miguelbalboa/MFRC522
    bblanchon/ArduinoJson
```

### Backend (Python FastAPI)

```bash
cd backend
python -m venv venv
source venv/bin/activate  # Windows: venv\Scripts\activate
pip install -r requirements.txt
python database/init_db.py  # Initialize database with sample data
python main.py              # Start server on http://0.0.0.0:8000
```

Access manager dashboard at: `http://<server-ip>:8000/static/index.html`

---

## Key Design Patterns

1. **Hardware Abstraction Layer (HAL):** Easy to swap OLED drivers, RFID modules
2. **State Machine Pattern:** Clear state transitions, non-blocking
3. **Dependency Injection:** Pass config/instances instead of globals where possible
4. **API Client Abstraction:** Can switch between HTTP, MQTT, or BLE with minimal changes
5. **Offline Fallback:** Local cache + sync when network returns
6. **Security First:** No plaintext PINs, all credentials hashed

