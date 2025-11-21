"""
security.py
Security utilities for password/PIN hashing and validation
"""

import bcrypt
import hashlib

def hash_password(password: str) -> str:
    """
    Hash a password/PIN using bcrypt
    
    Args:
        password: Plain text password or PIN
        
    Returns:
        Hashed password as string
    """
    # Convert to bytes and hash
    password_bytes = password.encode('utf-8')
    salt = bcrypt.gensalt()
    hashed = bcrypt.hashpw(password_bytes, salt)
    return hashed.decode('utf-8')

def verify_password(password: str, hashed: str) -> bool:
    """
    Verify a password against a hash
    
    Args:
        password: Plain text password
        hashed: Hashed password to verify against
        
    Returns:
        True if password matches hash
    """
    try:
        password_bytes = password.encode('utf-8')
        hashed_bytes = hashed.encode('utf-8')
        return bcrypt.checkpw(password_bytes, hashed_bytes)
    except Exception as e:
        print(f"Password verification error: {e}")
        return False

def hash_pin_sha256(pin: str) -> str:
    """
    Hash a PIN using SHA-256 (for compatibility with ESP32 implementation)
    Note: bcrypt is more secure, but SHA-256 is used for ESP32 compatibility
    
    Args:
        pin: Plain text PIN
        
    Returns:
        SHA-256 hash as hex string
    """
    return hashlib.sha256(pin.encode('utf-8')).hexdigest().upper()

def verify_pin_sha256(pin: str, hash_hex: str) -> bool:
    """
    Verify PIN against SHA-256 hash
    
    Args:
        pin: Plain text PIN
        hash_hex: Expected hash (hex string)
        
    Returns:
        True if PIN matches hash
    """
    computed_hash = hash_pin_sha256(pin)
    return computed_hash == hash_hex.upper()

