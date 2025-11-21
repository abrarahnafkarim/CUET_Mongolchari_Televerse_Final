/**
 * security.h
 * Security utilities for PIN hashing and validation
 */

#ifndef SECURITY_H
#define SECURITY_H

#include <Arduino.h>
#include "config.h"
#include "mbedtls/md.h"

/**
 * Security Utilities
 * Provides PIN hashing and credential validation
 */
class Security {
public:
  /**
   * Hash a PIN using SHA-256
   * @param pin Plain text PIN
   * @return Hashed PIN as hex string
   */
  static String hashPIN(const String& pin);
  
  /**
   * Verify a PIN against a hash
   * @param pin Plain text PIN
   * @param hash Expected hash
   * @return true if PIN matches hash
   */
  static bool verifyPIN(const String& pin, const String& hash);
  
  /**
   * Validate PIN format
   * @param pin PIN to validate
   * @return true if PIN format is valid
   */
  static bool isValidPIN(const String& pin);

private:
  /**
   * Convert byte array to hex string
   */
  static String bytesToHex(const uint8_t* data, size_t length);
};

#endif // SECURITY_H

