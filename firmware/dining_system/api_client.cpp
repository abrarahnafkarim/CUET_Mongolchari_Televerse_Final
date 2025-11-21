/**
 * api_client.cpp
 * Implementation of REST API client
 */

#include "api_client.h"
#include "wifi_manager.h"

bool APIClient::sendVerificationRequest(TransactionSession& session) {
  if (!WiFiManager::isConnected()) {
    DEBUG_PRINTLN("API: WiFi not connected");
    session.result = VerificationResult::ERROR_NETWORK;
    session.result_message = MSG_NETWORK_ERROR;
    return false;
  }
  
  DEBUG_PRINTLN("API: Sending verification request...");
  
  // Build JSON payload
  StaticJsonDocument<2048> doc;
  doc["session_id"] = session.session_id;
  doc["timestamp"] = session.timestamp;
  doc["rfid_uid"] = session.rfid_uid;
  doc["keypad_input"] = session.keypad_input;
  doc["face_captured"] = session.face_captured;
  
  // Add face image if captured (Base64 encoded)
  if (session.face_captured && session.face_image_base64.length() > 0) {
    doc["face_image_base64"] = session.face_image_base64;
  }
  
  String payload;
  serializeJson(doc, payload);
  
  DEBUG_PRINT("API: Payload size: ");
  DEBUG_PRINTLN(payload.length());
  
  // Send request
  StaticJsonDocument<1024> response;
  int status_code = httpPost(API_ENDPOINT_VERIFY, payload, response);
  
  if (status_code != 200) {
    DEBUG_PRINT("API: Request failed with status code: ");
    DEBUG_PRINTLN(status_code);
    session.result = VerificationResult::ERROR_NETWORK;
    session.result_message = MSG_NETWORK_ERROR;
    return false;
  }
  
  // Parse response
  String decision = response["decision"] | "ERROR";
  session.result_message = response["reason"] | "Unknown error";
  session.student_name = response["student_name"] | "";
  session.remaining_tokens = response["remaining_tokens"] | 0;
  
  // Map decision to result
  if (decision == "APPROVED") {
    session.result = VerificationResult::APPROVED;
  } else if (decision == "DENIED") {
    String reason = response["reason"] | "";
    if (reason.indexOf("already served") >= 0) {
      session.result = VerificationResult::DENIED_ALREADY_SERVED;
    } else if (reason.indexOf("invalid") >= 0) {
      session.result = VerificationResult::DENIED_INVALID_CREDENTIALS;
    } else if (reason.indexOf("inactive") >= 0) {
      session.result = VerificationResult::DENIED_INACTIVE_ACCOUNT;
    } else {
      session.result = VerificationResult::DENIED_MULTI_FACTOR_FAIL;
    }
  } else {
    session.result = VerificationResult::ERROR_SYSTEM;
  }
  
  DEBUG_PRINT("API: Decision: ");
  DEBUG_PRINTLN(decision);
  
  return true;
}

bool APIClient::enrollStudent(const StudentData& student_data) {
  if (!WiFiManager::isConnected()) {
    DEBUG_PRINTLN("API: WiFi not connected");
    return false;
  }
  
  DEBUG_PRINTLN("API: Enrolling student...");
  
  // Build JSON payload
  StaticJsonDocument<512> doc;
  doc["student_id"] = student_data.student_id;
  doc["name"] = student_data.name;
  doc["rfid_uid"] = student_data.rfid_uid;
  doc["pin"] = student_data.pin_hash;  // Note: Should be plain PIN, backend will hash
  doc["plan_type"] = student_data.plan_type;
  
  String payload;
  serializeJson(doc, payload);
  
  // Send request
  StaticJsonDocument<256> response;
  int status_code = httpPost(API_ENDPOINT_ENROLL, payload, response);
  
  if (status_code != 200) {
    DEBUG_PRINTLN("API: Enrollment failed");
    return false;
  }
  
  bool success = response["success"] | false;
  DEBUG_PRINT("API: Enrollment ");
  DEBUG_PRINTLN(success ? "successful" : "failed");
  
  return success;
}

bool APIClient::managerLogin(const String& pin, ManagerCredentials& credentials) {
  if (!WiFiManager::isConnected()) {
    DEBUG_PRINTLN("API: WiFi not connected");
    return false;
  }
  
  DEBUG_PRINTLN("API: Manager login...");
  
  // Build JSON payload
  StaticJsonDocument<256> doc;
  doc["pin"] = pin;
  
  String payload;
  serializeJson(doc, payload);
  
  // Send request
  StaticJsonDocument<256> response;
  int status_code = httpPost(API_ENDPOINT_MANAGER_LOGIN, payload, response);
  
  if (status_code != 200) {
    DEBUG_PRINTLN("API: Manager login failed");
    return false;
  }
  
  bool success = response["success"] | false;
  if (success) {
    credentials.authenticated = true;
    credentials.username = response["username"] | "Manager";
    credentials.auth_timestamp = millis();
    DEBUG_PRINTLN("API: Manager login successful");
  } else {
    DEBUG_PRINTLN("API: Manager login failed");
  }
  
  return success;
}

int APIClient::getRecentTransactions(TransactionRecord transactions[], int max_count) {
  if (!WiFiManager::isConnected()) {
    DEBUG_PRINTLN("API: WiFi not connected");
    return 0;
  }
  
  DEBUG_PRINTLN("API: Fetching recent transactions...");
  
  // Build endpoint with query parameter
  String endpoint = String(API_ENDPOINT_TRANSACTIONS) + "?limit=" + String(max_count);
  
  // Send request
  DynamicJsonDocument response(4096);
  int status_code = httpGet(endpoint, response);
  
  if (status_code != 200) {
    DEBUG_PRINTLN("API: Failed to fetch transactions");
    return 0;
  }
  
  // Parse transactions array
  JsonArray trans_array = response["transactions"];
  int count = 0;
  
  for (JsonObject trans : trans_array) {
    if (count >= max_count) break;
    
    transactions[count].timestamp = trans["timestamp"] | "";
    transactions[count].student_id = trans["student_id"] | "";
    transactions[count].student_name = trans["student_name"] | "";
    transactions[count].result = trans["result"] | "";
    transactions[count].reason = trans["reason"] | "";
    transactions[count].remaining_tokens = trans["remaining_tokens"] | 0;
    
    count++;
  }
  
  DEBUG_PRINT("API: Fetched ");
  DEBUG_PRINT(count);
  DEBUG_PRINTLN(" transactions");
  
  return count;
}

bool APIClient::ping() {
  if (!WiFiManager::isConnected()) {
    return false;
  }
  
  HTTPClient http;
  String url = API_BASE_URL + "/";
  
  http.begin(url);
  http.setTimeout(2000);
  
  int status_code = http.GET();
  http.end();
  
  return (status_code == 200);
}

int APIClient::httpPost(const String& endpoint, const String& payload, JsonDocument& response) {
  HTTPClient http;
  String url = API_BASE_URL + endpoint;
  
  DEBUG_PRINT("API: POST ");
  DEBUG_PRINTLN(url);
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(API_TIMEOUT_MS);
  
  int status_code = http.POST(payload);
  
  if (status_code == 200) {
    String response_body = http.getString();
    DEBUG_PRINT("API: Response: ");
    DEBUG_PRINTLN(response_body);
    
    DeserializationError error = deserializeJson(response, response_body);
    if (error) {
      DEBUG_PRINT("API: JSON parse error: ");
      DEBUG_PRINTLN(error.c_str());
      status_code = 0;
    }
  } else {
    DEBUG_PRINT("API: HTTP error: ");
    DEBUG_PRINTLN(status_code);
  }
  
  http.end();
  return status_code;
}

int APIClient::httpGet(const String& endpoint, JsonDocument& response) {
  HTTPClient http;
  String url = API_BASE_URL + endpoint;
  
  DEBUG_PRINT("API: GET ");
  DEBUG_PRINTLN(url);
  
  http.begin(url);
  http.setTimeout(API_TIMEOUT_MS);
  
  int status_code = http.GET();
  
  if (status_code == 200) {
    String response_body = http.getString();
    
    DeserializationError error = deserializeJson(response, response_body);
    if (error) {
      DEBUG_PRINT("API: JSON parse error: ");
      DEBUG_PRINTLN(error.c_str());
      status_code = 0;
    }
  } else {
    DEBUG_PRINT("API: HTTP error: ");
    DEBUG_PRINTLN(status_code);
  }
  
  http.end();
  return status_code;
}

