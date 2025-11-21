/**
 * rfid_reader.cpp
 * Implementation of RFID reader module
 */

#include "rfid_reader.h"

// Static member initialization
MFRC522* RFIDReader::rfid = nullptr;
bool RFIDReader::initialized = false;
String RFIDReader::last_uid = "";

bool RFIDReader::begin() {
  // Initialize SPI bus
  SPI.begin(RFID_SCK_PIN, RFID_MISO_PIN, RFID_MOSI_PIN, RFID_SS_PIN);
  
  // Create RFID instance
  rfid = new MFRC522(RFID_SS_PIN, RFID_RST_PIN);
  
  if (rfid == nullptr) {
    DEBUG_PRINTLN("RFID: Failed to create instance");
    return false;
  }
  
  // Initialize RFID module
  rfid->PCD_Init();
  delay(100);
  
  // Check if RFID module is connected
  byte version = rfid->PCD_ReadRegister(rfid->VersionReg);
  if (version == 0x00 || version == 0xFF) {
    DEBUG_PRINTLN("RFID: No module detected");
    delete rfid;
    rfid = nullptr;
    return false;
  }
  
  DEBUG_PRINT("RFID: Module detected, version: 0x");
  DEBUG_PRINTLN(version, HEX);
  
  initialized = true;
  return true;
}

bool RFIDReader::isCardPresent() {
  if (!initialized || rfid == nullptr) {
    return false;
  }
  
  // Check for new card
  return rfid->PICC_IsNewCardPresent();
}

bool RFIDReader::readCardUID(String& uid_buffer, unsigned long timeout_ms) {
  if (!initialized || rfid == nullptr) {
    DEBUG_PRINTLN("RFID: Not initialized");
    return false;
  }
  
  unsigned long start_time = millis();
  
  // Wait for card with timeout
  while (millis() - start_time < timeout_ms) {
    // Look for new card
    if (!rfid->PICC_IsNewCardPresent()) {
      delay(50);
      continue;
    }
    
    // Select one of the cards
    if (!rfid->PICC_ReadCardSerial()) {
      delay(50);
      continue;
    }
    
    // Card found and read successfully
    uid_buffer = uidToString(rfid->uid.uidByte, rfid->uid.size);
    last_uid = uid_buffer;
    
    DEBUG_PRINT("RFID: Card UID: ");
    DEBUG_PRINTLN(uid_buffer);
    
    // Halt PICC
    rfid->PICC_HaltA();
    
    // Stop encryption on PCD
    rfid->PCD_StopCrypto1();
    
    return true;
  }
  
  DEBUG_PRINTLN("RFID: Timeout waiting for card");
  return false;
}

String RFIDReader::getLastUID() {
  return last_uid;
}

void RFIDReader::reset() {
  if (!initialized || rfid == nullptr) {
    return;
  }
  
  rfid->PCD_Reset();
  delay(100);
  rfid->PCD_Init();
  last_uid = "";
}

bool RFIDReader::isReady() {
  return initialized && (rfid != nullptr);
}

String RFIDReader::uidToString(byte* uid, byte size) {
  String uid_string = "";
  for (byte i = 0; i < size; i++) {
    if (uid[i] < 0x10) {
      uid_string += "0";
    }
    uid_string += String(uid[i], HEX);
  }
  uid_string.toUpperCase();
  return uid_string;
}

