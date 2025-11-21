/**
 * api_client.h
 * REST API client for backend communication
 */

#ifndef API_CLIENT_H
#define API_CLIENT_H

#include <Arduino.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include "types.h"

/**
 * API Client
 * Handles HTTP communication with backend server
 */
class APIClient {
public:
  /**
   * Send verification request
   * @param session Transaction session data
   * @return true if request successful
   */
  static bool sendVerificationRequest(TransactionSession& session);
  
  /**
   * Send enrollment request
   * @param student_data Student data to enroll
   * @return true if enrollment successful
   */
  static bool enrollStudent(const StudentData& student_data);
  
  /**
   * Manager login
   * @param pin Manager PIN
   * @param credentials Credentials to fill
   * @return true if login successful
   */
  static bool managerLogin(const String& pin, ManagerCredentials& credentials);
  
  /**
   * Get recent transactions
   * @param transactions Array to fill with transactions
   * @param max_count Maximum number of transactions
   * @return Number of transactions retrieved
   */
  static int getRecentTransactions(TransactionRecord transactions[], int max_count);
  
  /**
   * Check if API server is reachable
   * @return true if server is reachable
   */
  static bool ping();

private:
  /**
   * Make HTTP POST request
   * @param endpoint API endpoint
   * @param payload JSON payload
   * @param response JSON response document
   * @return HTTP status code (200 = success, 0 = error)
   */
  static int httpPost(const String& endpoint, const String& payload, JsonDocument& response);
  
  /**
   * Make HTTP GET request
   * @param endpoint API endpoint
   * @param response JSON response document
   * @return HTTP status code (200 = success, 0 = error)
   */
  static int httpGet(const String& endpoint, JsonDocument& response);
};

#endif // API_CLIENT_H

