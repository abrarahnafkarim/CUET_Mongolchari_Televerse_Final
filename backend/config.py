"""
config.py
Configuration settings for IOTrix 2025 Dining System Backend
"""

import os
from datetime import time

# ============================================================================
# DATABASE CONFIGURATION
# ============================================================================
DATABASE_URL = "sqlite:///./data/dining_system.db"
DATABASE_ECHO = False  # Set True for SQL query logging

# ============================================================================
# SERVER CONFIGURATION
# ============================================================================
HOST = "0.0.0.0"  # Listen on all interfaces
PORT = 8000
DEBUG = True
RELOAD = True  # Auto-reload on code changes (development only)

# ============================================================================
# SECURITY CONFIGURATION
# ============================================================================
SECRET_KEY = "your-secret-key-change-in-production"
ALGORITHM = "HS256"
ACCESS_TOKEN_EXPIRE_MINUTES = 30

# Manager credentials (change in production)
DEFAULT_MANAGER_USERNAME = "admin"
DEFAULT_MANAGER_PIN = "1234"

# ============================================================================
# MEAL TIME WINDOWS
# ============================================================================
MEAL_SLOTS = {
    "breakfast": {
        "start": time(6, 0),   # 6:00 AM
        "end": time(10, 0)     # 10:00 AM
    },
    "lunch": {
        "start": time(11, 0),  # 11:00 AM
        "end": time(15, 0)     # 3:00 PM
    },
    "dinner": {
        "start": time(17, 0),  # 5:00 PM
        "end": time(21, 0)     # 9:00 PM
    }
}

# ============================================================================
# VERIFICATION POLICY
# ============================================================================
REQUIRE_FACE_MATCH = True
REQUIRE_RFID_OR_PIN = True
MIN_FACE_CONFIDENCE = 0.6  # Minimum confidence for face match (0-1)

# Multi-factor authentication requirements
MIN_FACTORS_FOR_APPROVAL = 2  # Minimum number of matching factors

# ============================================================================
# FACE RECOGNITION CONFIGURATION
# ============================================================================
USE_LOCAL_FACE_RECOGNITION = False  # Set True to use local OpenCV face_recognition
FACE_API_ENDPOINT = None  # External face API endpoint (if not local)

# Face image storage
FACE_IMAGE_DIR = "./data/face_images"
os.makedirs(FACE_IMAGE_DIR, exist_ok=True)

# ============================================================================
# LOGGING CONFIGURATION
# ============================================================================
LOG_LEVEL = "INFO"
LOG_FILE = "./data/logs/backend.log"
os.makedirs("./data/logs", exist_ok=True)

# ============================================================================
# CORS CONFIGURATION
# ============================================================================
CORS_ORIGINS = [
    "http://localhost",
    "http://localhost:8000",
    "http://127.0.0.1",
    "http://127.0.0.1:8000",
    "*"  # Allow all origins (for development only)
]

# ============================================================================
# DATA DIRECTORIES
# ============================================================================
os.makedirs("./data", exist_ok=True)

