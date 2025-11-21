"""
logging_helper.py
Transaction logging and audit trail utilities
"""

import logging
from datetime import datetime
from typing import Optional
import sys
import os

sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from config import LOG_LEVEL, LOG_FILE

# Configure logging
logging.basicConfig(
    level=getattr(logging, LOG_LEVEL),
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s',
    handlers=[
        logging.FileHandler(LOG_FILE),
        logging.StreamHandler()
    ]
)

logger = logging.getLogger("dining_system")

def log_verification_attempt(
    session_id: str,
    student_id: Optional[str],
    decision: str,
    reason: str,
    factors_matched: int,
    ip_address: Optional[str] = None
):
    """
    Log a verification attempt
    """
    logger.info(
        f"Verification | Session: {session_id} | Student: {student_id} | "
        f"Decision: {decision} | Reason: {reason} | Factors: {factors_matched} | "
        f"IP: {ip_address}"
    )

def log_enrollment(student_id: str, enrolled_by: Optional[str] = None):
    """
    Log a student enrollment
    """
    logger.info(
        f"Enrollment | Student: {student_id} | Enrolled by: {enrolled_by}"
    )

def log_manager_login(username: str, success: bool, ip_address: Optional[str] = None):
    """
    Log a manager login attempt
    """
    status = "SUCCESS" if success else "FAILED"
    logger.info(
        f"Manager Login | Username: {username} | Status: {status} | IP: {ip_address}"
    )

def log_suspicious_attempt(
    rfid_uid: Optional[str],
    reason: str,
    ip_address: Optional[str] = None
):
    """
    Log a suspicious/blocked attempt
    """
    logger.warning(
        f"SUSPICIOUS ATTEMPT | RFID: {rfid_uid} | Reason: {reason} | IP: {ip_address}"
    )

def log_system_event(event: str, details: str = ""):
    """
    Log a general system event
    """
    logger.info(f"System Event | {event} | {details}")

