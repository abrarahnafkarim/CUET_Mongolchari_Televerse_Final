"""
verify.py
Core verification endpoint - handles student authentication and meal approval
"""

from fastapi import APIRouter, Depends, HTTPException, Request
from sqlalchemy.orm import Session
from pydantic import BaseModel
from typing import Optional
from datetime import datetime
import sys
import os

sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from database.database import get_db
from database.models import Student, Transaction
from utils.security import verify_password, verify_pin_sha256
from utils.meal_slots import get_current_meal_slot, has_already_eaten_today
from utils.logging_helper import log_verification_attempt, log_suspicious_attempt
from config import MIN_FACTORS_FOR_APPROVAL, REQUIRE_FACE_MATCH

router = APIRouter()

# ============================================================================
# REQUEST/RESPONSE MODELS
# ============================================================================

class VerifyRequest(BaseModel):
    session_id: str
    timestamp: int
    rfid_uid: Optional[str] = None
    keypad_input: Optional[str] = None
    face_captured: bool = False
    face_image_base64: Optional[str] = None

class VerifyResponse(BaseModel):
    decision: str  # "APPROVED" or "DENIED"
    reason: str
    student_id: Optional[str] = None
    student_name: Optional[str] = None
    remaining_tokens: int = 0
    meal_slot: Optional[str] = None
    debug_info: Optional[dict] = None

# ============================================================================
# VERIFICATION ENDPOINT
# ============================================================================

@router.post("/verify", response_model=VerifyResponse)
async def verify_student(
    request: VerifyRequest,
    http_request: Request,
    db: Session = Depends(get_db)
):
    """
    Verify a student's identity and meal eligibility
    
    Multi-factor authentication:
    - Face recognition (if captured)
    - RFID card UID
    - PIN/ID from keypad
    
    Returns approval/denial decision with reason
    """
    
    # Get client IP
    client_ip = http_request.client.host if http_request.client else None
    
    # Get current meal slot
    current_meal_slot = get_current_meal_slot()
    
    if current_meal_slot is None:
        return VerifyResponse(
            decision="DENIED",
            reason="Outside meal hours",
            meal_slot=None
        )
    
    # Initialize verification state
    matched_student = None
    factors_matched = 0
    reasons = []
    
    # ========================================================================
    # FACTOR 1: RFID CARD
    # ========================================================================
    
    if request.rfid_uid:
        student_by_rfid = db.query(Student).filter(
            Student.rfid_uid == request.rfid_uid
        ).first()
        
        if student_by_rfid:
            matched_student = student_by_rfid
            factors_matched += 1
            reasons.append("RFID matched")
        else:
            reasons.append("RFID not found")
            log_suspicious_attempt(request.rfid_uid, "Unknown RFID", client_ip)
    
    # ========================================================================
    # FACTOR 2: PIN/ID from keypad
    # ========================================================================
    
    if request.keypad_input:
        # Try as student ID first
        student_by_id = db.query(Student).filter(
            Student.student_id == request.keypad_input
        ).first()
        
        if student_by_id:
            if matched_student is None or matched_student.id == student_by_id.id:
                matched_student = student_by_id
                factors_matched += 1
                reasons.append("Student ID matched")
            else:
                # Conflict: RFID and ID point to different students
                log_suspicious_attempt(
                    request.rfid_uid,
                    "RFID/ID mismatch - potential fraud",
                    client_ip
                )
                return VerifyResponse(
                    decision="DENIED",
                    reason="Authentication conflict - contact administrator",
                    meal_slot=current_meal_slot
                )
        else:
            # Try as PIN if we have a matched student
            if matched_student:
                if verify_pin_sha256(request.keypad_input, matched_student.pin_hash):
                    factors_matched += 1
                    reasons.append("PIN matched")
                else:
                    reasons.append("PIN incorrect")
            else:
                reasons.append("Student ID not found")
    
    # ========================================================================
    # FACTOR 3: FACE RECOGNITION (placeholder - implement face matching)
    # ========================================================================
    
    if request.face_captured and request.face_image_base64:
        # TODO: Implement actual face recognition
        # For now, assume face matches if we have a matched student
        if matched_student:
            # Placeholder: In production, call face recognition API/model
            # face_matches = verify_face(request.face_image_base64, matched_student.face_encoding)
            face_matches = True  # Placeholder
            
            if face_matches:
                factors_matched += 1
                reasons.append("Face matched")
            else:
                reasons.append("Face mismatch")
                log_suspicious_attempt(
                    request.rfid_uid,
                    "Face mismatch - potential impersonation",
                    client_ip
                )
    
    # ========================================================================
    # DECISION LOGIC
    # ========================================================================
    
    # Check if we have a matched student
    if matched_student is None:
        decision = "DENIED"
        reason = "No matching student found"
        
        # Log transaction
        transaction = Transaction(
            session_id=request.session_id,
            timestamp=datetime.utcnow(),
            rfid_uid=request.rfid_uid,
            keypad_input=request.keypad_input,
            face_captured=request.face_captured,
            decision=decision,
            reason=reason,
            factors_matched=factors_matched,
            meal_slot=current_meal_slot,
            ip_address=client_ip
        )
        db.add(transaction)
        db.commit()
        
        log_verification_attempt(
            request.session_id, None, decision, reason, factors_matched, client_ip
        )
        
        return VerifyResponse(
            decision=decision,
            reason=reason,
            meal_slot=current_meal_slot,
            debug_info={"reasons": reasons}
        )
    
    # Check if sufficient factors matched
    if factors_matched < MIN_FACTORS_FOR_APPROVAL:
        decision = "DENIED"
        reason = f"Insufficient authentication factors ({factors_matched}/{MIN_FACTORS_FOR_APPROVAL})"
    
    # Check if student is active
    elif not matched_student.is_active:
        decision = "DENIED"
        reason = "Account inactive - contact administrator"
    
    # Check if already eaten in this meal slot
    elif has_already_eaten_today(db, matched_student.id, current_meal_slot):
        decision = "DENIED"
        reason = f"Already served for {current_meal_slot}"
    
    # Check remaining tokens
    elif matched_student.remaining_tokens <= 0:
        decision = "DENIED"
        reason = "Insufficient meal balance"
    
    # All checks passed - APPROVE
    else:
        decision = "APPROVED"
        reason = "All checks passed"
        
        # Deduct token
        matched_student.remaining_tokens -= 1
        db.commit()
    
    # Log transaction
    transaction = Transaction(
        session_id=request.session_id,
        student_id=matched_student.id,
        timestamp=datetime.utcnow(),
        rfid_uid=request.rfid_uid,
        keypad_input=request.keypad_input,
        face_captured=request.face_captured,
        decision=decision,
        reason=reason,
        factors_matched=factors_matched,
        meal_slot=current_meal_slot,
        remaining_tokens=matched_student.remaining_tokens,
        ip_address=client_ip
    )
    db.add(transaction)
    db.commit()
    
    log_verification_attempt(
        request.session_id,
        matched_student.student_id,
        decision,
        reason,
        factors_matched,
        client_ip
    )
    
    return VerifyResponse(
        decision=decision,
        reason=reason,
        student_id=matched_student.student_id,
        student_name=matched_student.name,
        remaining_tokens=matched_student.remaining_tokens,
        meal_slot=current_meal_slot,
        debug_info={"reasons": reasons, "factors_matched": factors_matched}
    )

