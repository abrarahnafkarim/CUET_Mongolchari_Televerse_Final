/**
 * rfid_reader.h
 * RFID reader module wrapper (MFRC522)
 * Abstraction allows easy replacement with other RFID modules
 */

#ifndef RFID_READER_H
#define RFID_READER_H

#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include "config.h"

/**
 * RFID Reader Manager
 * Provides abstraction over MFRC522 RFID module
 */
class RFIDReader {
public:
  /**
   * Initialize RFID reader
   * @return true if successful
   */
  static bool begin();
  
  /**
   * Check if a card is present
   * @return true if card detected
   */
  static bool isCardPresent();
  
  /**
   * Read card UID
   * @param uid_buffer Buffer to store UID (will be hex string)
   * @param timeout_ms Timeout for card detection
   * @return true if card read successfully
   */
  static bool readCardUID(String& uid_buffer, unsigned long timeout_ms = RFID_READ_TIMEOUT_MS);
  
  /**
   * Get last read UID
   * @return Last UID as hex string
   */
  static String getLastUID();
  
  /**
   * Reset reader
   */
  static void reset();
  
  /**
   * Check if reader is ready
   */
  static bool isReady();

private:
  static MFRC522* rfid;
  static bool initialized;
  static String last_uid;
  
  /**
   * Convert UID byte array to hex string
   */
  static String uidToString(byte* uid, byte size);
};

#endif // RFID_READER_H

