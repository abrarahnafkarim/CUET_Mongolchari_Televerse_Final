# API Documentation
## IOTrix 2025 - Dining System REST API

**Base URL:** `http://<server-ip>:8000`  
**API Version:** 1.0.0  
**Protocol:** HTTP/HTTPS  
**Format:** JSON

---

## Table of Contents

- [Authentication](#authentication)
- [Verification Endpoints](#verification-endpoints)
- [Enrollment Endpoints](#enrollment-endpoints)
- [Manager Endpoints](#manager-endpoints)
- [Statistics Endpoints](#statistics-endpoints)
- [Error Handling](#error-handling)
- [Rate Limiting](#rate-limiting)

---

## Authentication

Most endpoints do not require authentication for ESP32 device requests. Manager endpoints require PIN-based authentication.

### Manager Authentication Flow

1. Call `POST /api/manager-login` with PIN
2. Store authentication state in client
3. Include credentials in subsequent requests (if implementing token-based auth)

---

## Verification Endpoints

### POST /api/verify

Verify a student's identity and meal eligibility.

**Request:**
```json
POST /api/verify
Content-Type: application/json

{
  "session_id": "string",           // Required: Unique session identifier
  "timestamp": integer,              // Required: Unix timestamp (seconds)
  "rfid_uid": "string",              // Optional: RFID card UID (hex)
  "keypad_input": "string",          // Optional: PIN or Student ID
  "face_captured": boolean,          // Required: Whether face was captured
  "face_image_base64": "string"      // Optional: Base64-encoded JPEG image
}
```

**Response:**
```json
{
  "decision": "APPROVED" | "DENIED", // Verification decision
  "reason": "string",                // Human-readable reason
  "student_id": "string" | null,     // Student ID if found
  "student_name": "string" | null,   // Student name if found
  "remaining_tokens": integer,       // Remaining meal tokens
  "meal_slot": "string" | null,      // Current meal slot (breakfast/lunch/dinner)
  "debug_info": {                    // Optional debug information
    "reasons": ["string"],
    "factors_matched": integer
  }
}
```

**Decision Types:**
- `APPROVED` - Student verified and eligible
- `DENIED` - Student verification failed or ineligible

**Denial Reasons:**
- "Outside meal hours" - Not within any meal slot
- "No matching student found" - No student matches provided credentials
- "Insufficient authentication factors" - Less than 2 factors matched
- "Account inactive" - Student account is disabled
- "Already served for [meal_slot]" - Double-serving prevention
- "Insufficient meal balance" - No tokens remaining
- "Authentication conflict" - RFID and PIN point to different students

**Example:**
```bash
curl -X POST http://localhost:8000/api/verify \
  -H "Content-Type: application/json" \
  -d '{
    "session_id": "1732176520_12345",
    "timestamp": 1732176520,
    "rfid_uid": "04A1B2C3D4E5",
    "keypad_input": "1111",
    "face_captured": true
  }'
```

---

## Enrollment Endpoints

### POST /api/enroll-student

Enroll a new student in the system.

**Request:**
```json
POST /api/enroll-student
Content-Type: application/json

{
  "student_id": "string",      // Required: Unique student ID
  "name": "string",            // Required: Student full name
  "email": "string",           // Optional: Student email
  "rfid_uid": "string",        // Optional: RFID card UID (hex)
  "pin": "string",             // Optional: Plain PIN (will be hashed)
  "plan_type": "string",       // Optional: "monthly", "per-meal", "unlimited"
  "initial_tokens": integer    // Optional: Initial meal token count (default: 60)
}
```

**Response:**
```json
{
  "success": boolean,          // Enrollment result
  "message": "string",         // Result message
  "student_id": "string" | null // Student ID if successful
}
```

**Error Messages:**
- "Student ID already exists"
- "RFID card already registered"
- "Email already registered"
- "Enrollment failed: [error details]"

**Example:**
```bash
curl -X POST http://localhost:8000/api/enroll-student \
  -H "Content-Type: application/json" \
  -d '{
    "student_id": "STU999",
    "name": "Test Student",
    "email": "test@university.edu",
    "rfid_uid": "04AABBCCDDEE",
    "pin": "9999",
    "plan_type": "monthly",
    "initial_tokens": 60
  }'
```

---

## Manager Endpoints

### POST /api/manager-login

Authenticate a manager user.

**Request:**
```json
POST /api/manager-login
Content-Type: application/json

{
  "pin": "string"  // Required: Manager PIN
}
```

**Response:**
```json
{
  "success": boolean,           // Login result
  "username": "string" | null,  // Manager username if successful
  "message": "string" | null    // Result message
}
```

**Example:**
```bash
curl -X POST http://localhost:8000/api/manager-login \
  -H "Content-Type: application/json" \
  -d '{"pin": "1234"}'
```

---

### GET /api/transactions/recent

Get recent verification transactions.

**Query Parameters:**
- `limit` (optional): Maximum number of transactions to return (default: 50)

**Request:**
```
GET /api/transactions/recent?limit=100
```

**Response:**
```json
{
  "transactions": [
    {
      "id": integer,                  // Transaction database ID
      "session_id": "string",         // Session identifier
      "timestamp": "string",          // ISO 8601 timestamp
      "student_id": "string" | null,  // Student ID
      "student_name": "string" | null,// Student name
      "decision": "string",           // "APPROVED" or "DENIED"
      "reason": "string",             // Decision reason
      "meal_slot": "string" | null,   // Meal slot
      "remaining_tokens": integer | null, // Tokens remaining
      "factors_matched": integer      // Number of factors matched (0-3)
    }
  ],
  "total_count": integer  // Total transactions in database
}
```

**Example:**
```bash
curl http://localhost:8000/api/transactions/recent?limit=10
```

---

## Statistics Endpoints

### GET /api/stats

Get system statistics for dashboard.

**Request:**
```
GET /api/stats
```

**Response:**
```json
{
  "total_students": integer,      // Total enrolled students
  "active_students": integer,     // Active students
  "today_approved": integer,      // Approved transactions today
  "today_denied": integer,        // Denied transactions today
  "today_suspicious": integer     // Suspicious attempts today
}
```

**Example:**
```bash
curl http://localhost:8000/api/stats
```

---

## Error Handling

### HTTP Status Codes

- **200 OK** - Request successful
- **400 Bad Request** - Invalid request data
- **401 Unauthorized** - Authentication failed
- **404 Not Found** - Resource not found
- **500 Internal Server Error** - Server error

### Error Response Format

```json
{
  "detail": "Error message description"
}
```

---

## Rate Limiting

Currently, no rate limiting is implemented. In production:
- Implement rate limiting per IP address
- Limit: 100 requests per minute per IP
- Response: HTTP 429 Too Many Requests

---

## Data Types

### Meal Slots
```
"breakfast" - 6:00 AM - 10:00 AM
"lunch"     - 11:00 AM - 3:00 PM
"dinner"    - 5:00 PM - 9:00 PM
```

### Plan Types
```
"monthly"    - Fixed monthly token allocation
"per-meal"   - Pay-per-meal
"unlimited"  - Unlimited meals
```

### RFID UID Format
- Hex string without separators
- Example: "04A1B2C3D4E5"
- Case-insensitive

### PIN Format
- 4-8 digit numeric string
- Stored as SHA-256 hash
- Example: "1234"

---

## Interactive API Documentation

FastAPI provides interactive API documentation:

**Swagger UI:**
```
http://<server-ip>:8000/docs
```

**ReDoc:**
```
http://<server-ip>:8000/redoc
```

---

## Example Integration (ESP32)

```cpp
#include <HTTPClient.h>
#include <ArduinoJson.h>

void sendVerificationRequest() {
  HTTPClient http;
  String url = "http://192.168.1.100:8000/api/verify";
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  
  // Build JSON payload
  StaticJsonDocument<1024> doc;
  doc["session_id"] = "session_123";
  doc["timestamp"] = 1732176520;
  doc["rfid_uid"] = "04A1B2C3D4E5";
  doc["keypad_input"] = "1111";
  doc["face_captured"] = false;
  
  String payload;
  serializeJson(doc, payload);
  
  // Send POST request
  int statusCode = http.POST(payload);
  
  if (statusCode == 200) {
    String response = http.getString();
    
    StaticJsonDocument<512> responseDoc;
    deserializeJson(responseDoc, response);
    
    String decision = responseDoc["decision"];
    String reason = responseDoc["reason"];
    
    if (decision == "APPROVED") {
      // Handle approval
    } else {
      // Handle denial
    }
  }
  
  http.end();
}
```

---

## Webhooks (Future Feature)

Planned webhook support for real-time notifications:

```
POST /api/webhooks/register
{
  "url": "https://your-server.com/webhook",
  "events": ["verification", "enrollment", "suspicious_attempt"]
}
```

---

## Version History

- **v1.0.0** (2025-11-21) - Initial release
  - Student verification endpoint
  - Enrollment endpoint
  - Manager authentication
  - Transaction history
  - Statistics endpoint

---

For more information, see:
- [Main README](../README.md)
- [Hardware Specification](../HARDWARE_SPEC.md)
- [Project Structure](../PROJECT_STRUCTURE.md)

