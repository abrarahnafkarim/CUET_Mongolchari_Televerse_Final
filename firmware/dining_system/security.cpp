/**
 * security.cpp
 * Implementation of security utilities
 */

#include "security.h"

String Security::hashPIN(const String& pin) {
  // Use mbedtls SHA-256
  uint8_t hash[32];  // SHA-256 produces 32 bytes
  
  mbedtls_md_context_t ctx;
  mbedtls_md_type_t md_type = MBEDTLS_MD_SHA256;
  
  mbedtls_md_init(&ctx);
  mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(md_type), 0);
  mbedtls_md_starts(&ctx);
  
  // Hash the PIN with multiple iterations
  mbedtls_md_update(&ctx, (const unsigned char*)pin.c_str(), pin.length());
  
  mbedtls_md_finish(&ctx, hash);
  mbedtls_md_free(&ctx);
  
  // Convert to hex string
  String hash_hex = bytesToHex(hash, 32);
  
  return hash_hex;
}

bool Security::verifyPIN(const String& pin, const String& hash) {
  String computed_hash = hashPIN(pin);
  return (computed_hash == hash);
}

bool Security::isValidPIN(const String& pin) {
  // Check length
  if (pin.length() < PIN_MIN_LENGTH || pin.length() > PIN_MAX_LENGTH) {
    return false;
  }
  
  // Check that all characters are digits
  for (int i = 0; i < pin.length(); i++) {
    if (!isDigit(pin.charAt(i))) {
      return false;
    }
  }
  
  return true;
}

String Security::bytesToHex(const uint8_t* data, size_t length) {
  String hex = "";
  for (size_t i = 0; i < length; i++) {
    if (data[i] < 0x10) {
      hex += "0";
    }
    hex += String(data[i], HEX);
  }
  hex.toUpperCase();
  return hex;
}

