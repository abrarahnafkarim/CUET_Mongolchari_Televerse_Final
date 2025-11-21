/**
 * storage_manager.h
 * SPIFFS/LittleFS storage manager for logs and cache
 */

#ifndef STORAGE_MANAGER_H
#define STORAGE_MANAGER_H

#include <Arduino.h>
#include <SPIFFS.h>
#include "config.h"
#include "types.h"

/**
 * Storage Manager
 * Handles persistent storage of logs and student cache
 */
class StorageManager {
public:
  /**
   * Initialize storage system
   * @return true if successful
   */
  static bool begin();
  
  /**
   * Log a transaction
   * @param session Transaction session
   */
  static void logTransaction(const TransactionSession& session);
  
  /**
   * Get recent transactions from log
   * @param transactions Array to fill
   * @param max_count Maximum number of transactions
   * @return Number of transactions read
   */
  static int getRecentTransactions(TransactionRecord transactions[], int max_count);
  
  /**
   * Cache student data for offline mode
   * @param student Student data
   */
  static void cacheStudent(const StudentData& student);
  
  /**
   * Get cached student by RFID UID
   * @param rfid_uid RFID UID
   * @param student Student data to fill
   * @return true if found
   */
  static bool getCachedStudent(const String& rfid_uid, StudentData& student);
  
  /**
   * Clear all logs
   */
  static void clearLogs();
  
  /**
   * Get storage statistics
   * @param total_bytes Total storage space
   * @param used_bytes Used storage space
   */
  static void getStorageInfo(size_t& total_bytes, size_t& used_bytes);

private:
  static bool initialized;
  
  /**
   * Check and rotate log file if too large
   */
  static void rotateLogIfNeeded();
};

#endif // STORAGE_MANAGER_H

