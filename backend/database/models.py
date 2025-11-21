"""
models.py
SQLAlchemy database models for dining system
"""

from sqlalchemy import Column, Integer, String, Boolean, DateTime, Float, ForeignKey, Text
from sqlalchemy.ext.declarative import declarative_base
from sqlalchemy.orm import relationship
from datetime import datetime

Base = declarative_base()

# ============================================================================
# STUDENT MODEL
# ============================================================================

class Student(Base):
    """
    Student model - stores student information and credentials
    """
    __tablename__ = "students"
    
    id = Column(Integer, primary_key=True, index=True)
    student_id = Column(String(50), unique=True, index=True, nullable=False)
    name = Column(String(100), nullable=False)
    email = Column(String(100), unique=True, nullable=True)
    
    # Authentication factors
    rfid_uid = Column(String(50), unique=True, index=True, nullable=True)
    pin_hash = Column(String(256), nullable=True)
    face_encoding = Column(Text, nullable=True)  # JSON-encoded face embedding
    
    # Account status
    is_active = Column(Boolean, default=True)
    plan_type = Column(String(20), default="monthly")  # monthly, per-meal, unlimited
    remaining_tokens = Column(Integer, default=60)  # Meal tokens remaining
    
    # Timestamps
    created_at = Column(DateTime, default=datetime.utcnow)
    updated_at = Column(DateTime, default=datetime.utcnow, onupdate=datetime.utcnow)
    
    # Relationships
    transactions = relationship("Transaction", back_populates="student")
    
    def __repr__(self):
        return f"<Student(id={self.student_id}, name={self.name})>"

# ============================================================================
# TRANSACTION MODEL
# ============================================================================

class Transaction(Base):
    """
    Transaction model - logs all verification attempts
    """
    __tablename__ = "transactions"
    
    id = Column(Integer, primary_key=True, index=True)
    session_id = Column(String(100), unique=True, index=True)
    
    # Student reference
    student_id = Column(Integer, ForeignKey("students.id"), nullable=True)
    
    # Verification details
    timestamp = Column(DateTime, default=datetime.utcnow, index=True)
    rfid_uid = Column(String(50), nullable=True)
    keypad_input = Column(String(50), nullable=True)  # PIN or ID entered
    face_captured = Column(Boolean, default=False)
    face_confidence = Column(Float, nullable=True)  # Face match confidence (0-1)
    
    # Result
    decision = Column(String(20), nullable=False)  # APPROVED, DENIED
    reason = Column(String(200), nullable=True)
    factors_matched = Column(Integer, default=0)  # Number of factors matched
    
    # Meal slot
    meal_slot = Column(String(20), nullable=True)  # breakfast, lunch, dinner
    
    # Post-transaction state
    remaining_tokens = Column(Integer, nullable=True)
    
    # Metadata
    ip_address = Column(String(50), nullable=True)
    device_id = Column(String(100), nullable=True)
    
    # Relationships
    student = relationship("Student", back_populates="transactions")
    
    def __repr__(self):
        return f"<Transaction(id={self.id}, decision={self.decision}, time={self.timestamp})>"

# ============================================================================
# MANAGER MODEL
# ============================================================================

class Manager(Base):
    """
    Manager model - manager accounts for dashboard access
    """
    __tablename__ = "managers"
    
    id = Column(Integer, primary_key=True, index=True)
    username = Column(String(50), unique=True, index=True, nullable=False)
    pin_hash = Column(String(256), nullable=False)
    full_name = Column(String(100), nullable=True)
    
    # Permissions
    can_approve = Column(Boolean, default=True)
    can_enroll = Column(Boolean, default=True)
    can_view_logs = Column(Boolean, default=True)
    
    # Timestamps
    created_at = Column(DateTime, default=datetime.utcnow)
    last_login = Column(DateTime, nullable=True)
    
    def __repr__(self):
        return f"<Manager(username={self.username})>"

# ============================================================================
# BLOCKED ATTEMPTS MODEL
# ============================================================================

class BlockedAttempt(Base):
    """
    Blocked/suspicious attempts - for security monitoring
    """
    __tablename__ = "blocked_attempts"
    
    id = Column(Integer, primary_key=True, index=True)
    timestamp = Column(DateTime, default=datetime.utcnow, index=True)
    
    rfid_uid = Column(String(50), nullable=True)
    reason = Column(String(200))
    ip_address = Column(String(50), nullable=True)
    
    # Details
    factors_attempted = Column(Integer, default=0)
    suspicious_score = Column(Float, default=0.0)
    
    def __repr__(self):
        return f"<BlockedAttempt(id={self.id}, reason={self.reason})>"

