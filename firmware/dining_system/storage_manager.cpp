/**
 * storage_manager.cpp
 * Implementation of storage manager
 */

#include "storage_manager.h"

// Static member initialization
bool StorageManager::initialized = false;

bool StorageManager::begin() {
  DEBUG_PRINTLN("Storage: Initializing SPIFFS...");
  
  if (!SPIFFS.begin(true)) {  // true = format if mount fails
    DEBUG_PRINTLN("Storage: SPIFFS mount failed");
    return false;
  }
  
  initialized = true;
  
  // Print storage info
  size_t total, used;
  getStorageInfo(total, used);
  DEBUG_PRINT("Storage: Total: ");
  DEBUG_PRINT(total / 1024);
  DEBUG_PRINT(" KB, Used: ");
  DEBUG_PRINT(used / 1024);
  DEBUG_PRINTLN(" KB");
  
  return true;
}

void StorageManager::logTransaction(const TransactionSession& session) {
  if (!initialized) {
    DEBUG_PRINTLN("Storage: Not initialized");
    return;
  }
  
  // Check if log rotation needed
  rotateLogIfNeeded();
  
  // Open log file in append mode
  File log_file = SPIFFS.open(LOG_FILE_PATH, FILE_APPEND);
  if (!log_file) {
    DEBUG_PRINTLN("Storage: Failed to open log file");
    return;
  }
  
  // Write log entry (CSV format)
  log_file.print(session.timestamp);
  log_file.print(",");
  log_file.print(session.student_id);
  log_file.print(",");
  log_file.print(session.student_name);
  log_file.print(",");
  log_file.print(verificationResultToString(session.result));
  log_file.print(",");
  log_file.print(session.result_message);
  log_file.print(",");
  log_file.print(session.rfid_uid);
  log_file.print(",");
  log_file.println(session.remaining_tokens);
  
  log_file.close();
  
  DEBUG_PRINTLN("Storage: Transaction logged");
}

int StorageManager::getRecentTransactions(TransactionRecord transactions[], int max_count) {
  if (!initialized) {
    return 0;
  }
  
  // Open log file for reading
  File log_file = SPIFFS.open(LOG_FILE_PATH, FILE_READ);
  if (!log_file) {
    DEBUG_PRINTLN("Storage: Log file not found");
    return 0;
  }
  
  // Read all lines into a temporary array
  String lines[100];  // Max 100 recent transactions
  int line_count = 0;
  
  while (log_file.available() && line_count < 100) {
    String line = log_file.readStringUntil('\n');
    if (line.length() > 0) {
      lines[line_count++] = line;
    }
  }
  
  log_file.close();
  
  // Return the most recent transactions (from end of file)
  int count = 0;
  int start_index = max(0, line_count - max_count);
  
  for (int i = start_index; i < line_count; i++) {
    String line = lines[i];
    
    // Parse CSV line
    int idx = 0;
    int field = 0;
    String fields[7];
    
    while (idx < line.length() && field < 7) {
      int next_comma = line.indexOf(',', idx);
      if (next_comma == -1) {
        fields[field++] = line.substring(idx);
        break;
      } else {
        fields[field++] = line.substring(idx, next_comma);
        idx = next_comma + 1;
      }
    }
    
    // Fill transaction record
    if (field >= 7) {
      transactions[count].timestamp = fields[0];
      transactions[count].student_id = fields[1];
      transactions[count].student_name = fields[2];
      transactions[count].result = fields[3];
      transactions[count].reason = fields[4];
      transactions[count].remaining_tokens = fields[6].toInt();
      count++;
    }
  }
  
  DEBUG_PRINT("Storage: Loaded ");
  DEBUG_PRINT(count);
  DEBUG_PRINTLN(" transactions");
  
  return count;
}

void StorageManager::cacheStudent(const StudentData& student) {
  if (!initialized) {
    return;
  }
  
  // For simplicity, append to cache file
  // In production, use proper JSON structure
  File cache_file = SPIFFS.open(CACHE_FILE_PATH, FILE_APPEND);
  if (!cache_file) {
    DEBUG_PRINTLN("Storage: Failed to open cache file");
    return;
  }
  
  // Write student data (CSV format)
  cache_file.print(student.student_id);
  cache_file.print(",");
  cache_file.print(student.name);
  cache_file.print(",");
  cache_file.print(student.rfid_uid);
  cache_file.print(",");
  cache_file.print(student.pin_hash);
  cache_file.print(",");
  cache_file.print(student.is_active ? "1" : "0");
  cache_file.print(",");
  cache_file.print(student.remaining_tokens);
  cache_file.print(",");
  cache_file.println(student.plan_type);
  
  cache_file.close();
  
  DEBUG_PRINTLN("Storage: Student cached");
}

bool StorageManager::getCachedStudent(const String& rfid_uid, StudentData& student) {
  if (!initialized) {
    return false;
  }
  
  // Open cache file for reading
  File cache_file = SPIFFS.open(CACHE_FILE_PATH, FILE_READ);
  if (!cache_file) {
    DEBUG_PRINTLN("Storage: Cache file not found");
    return false;
  }
  
  // Search for matching RFID UID
  while (cache_file.available()) {
    String line = cache_file.readStringUntil('\n');
    
    // Parse CSV line
    int idx = 0;
    String fields[7];
    int field = 0;
    
    while (idx < line.length() && field < 7) {
      int next_comma = line.indexOf(',', idx);
      if (next_comma == -1) {
        fields[field++] = line.substring(idx);
        break;
      } else {
        fields[field++] = line.substring(idx, next_comma);
        idx = next_comma + 1;
      }
    }
    
    // Check if RFID matches
    if (field >= 7 && fields[2] == rfid_uid) {
      student.student_id = fields[0];
      student.name = fields[1];
      student.rfid_uid = fields[2];
      student.pin_hash = fields[3];
      student.is_active = (fields[4] == "1");
      student.remaining_tokens = fields[5].toInt();
      student.plan_type = fields[6];
      
      cache_file.close();
      DEBUG_PRINTLN("Storage: Student found in cache");
      return true;
    }
  }
  
  cache_file.close();
  DEBUG_PRINTLN("Storage: Student not found in cache");
  return false;
}

void StorageManager::clearLogs() {
  if (!initialized) {
    return;
  }
  
  if (SPIFFS.exists(LOG_FILE_PATH)) {
    SPIFFS.remove(LOG_FILE_PATH);
    DEBUG_PRINTLN("Storage: Logs cleared");
  }
}

void StorageManager::getStorageInfo(size_t& total_bytes, size_t& used_bytes) {
  if (!initialized) {
    total_bytes = 0;
    used_bytes = 0;
    return;
  }
  
  total_bytes = SPIFFS.totalBytes();
  used_bytes = SPIFFS.usedBytes();
}

void StorageManager::rotateLogIfNeeded() {
  if (!initialized) {
    return;
  }
  
  // Check log file size
  if (!SPIFFS.exists(LOG_FILE_PATH)) {
    return;
  }
  
  File log_file = SPIFFS.open(LOG_FILE_PATH, FILE_READ);
  if (!log_file) {
    return;
  }
  
  size_t size = log_file.size();
  log_file.close();
  
  // If file is too large, rotate it
  if (size > (MAX_LOG_SIZE_KB * 1024)) {
    DEBUG_PRINTLN("Storage: Rotating log file...");
    
    // Rename old log to backup
    if (SPIFFS.exists("/transaction_log_old.txt")) {
      SPIFFS.remove("/transaction_log_old.txt");
    }
    SPIFFS.rename(LOG_FILE_PATH, "/transaction_log_old.txt");
    
    DEBUG_PRINTLN("Storage: Log rotated");
  }
}

