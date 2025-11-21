"""
enrollment.py
Student enrollment endpoint
"""

from fastapi import APIRouter, Depends, HTTPException
from sqlalchemy.orm import Session
from pydantic import BaseModel
from typing import Optional
import sys
import os

sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from database.database import get_db
from database.models import Student
from utils.security import hash_pin_sha256
from utils.logging_helper import log_enrollment

router = APIRouter()

# ============================================================================
# REQUEST/RESPONSE MODELS
# ============================================================================

class EnrollRequest(BaseModel):
    student_id: str
    name: str
    email: Optional[str] = None
    rfid_uid: Optional[str] = None
    pin: Optional[str] = None  # Plain PIN (will be hashed)
    plan_type: str = "monthly"
    initial_tokens: int = 60

class EnrollResponse(BaseModel):
    success: bool
    message: str
    student_id: Optional[str] = None

# ============================================================================
# ENROLLMENT ENDPOINT
# ============================================================================

@router.post("/enroll-student", response_model=EnrollResponse)
async def enroll_student(
    request: EnrollRequest,
    db: Session = Depends(get_db)
):
    """
    Enroll a new student in the system
    
    Creates a new student record with authentication factors
    """
    
    # Check if student ID already exists
    existing_student = db.query(Student).filter(
        Student.student_id == request.student_id
    ).first()
    
    if existing_student:
        return EnrollResponse(
            success=False,
            message="Student ID already exists"
        )
    
    # Check if RFID already registered
    if request.rfid_uid:
        existing_rfid = db.query(Student).filter(
            Student.rfid_uid == request.rfid_uid
        ).first()
        
        if existing_rfid:
            return EnrollResponse(
                success=False,
                message="RFID card already registered"
            )
    
    # Check if email already registered
    if request.email:
        existing_email = db.query(Student).filter(
            Student.email == request.email
        ).first()
        
        if existing_email:
            return EnrollResponse(
                success=False,
                message="Email already registered"
            )
    
    # Hash PIN if provided
    pin_hash = None
    if request.pin:
        pin_hash = hash_pin_sha256(request.pin)
    
    # Create new student
    new_student = Student(
        student_id=request.student_id,
        name=request.name,
        email=request.email,
        rfid_uid=request.rfid_uid,
        pin_hash=pin_hash,
        is_active=True,
        plan_type=request.plan_type,
        remaining_tokens=request.initial_tokens
    )
    
    try:
        db.add(new_student)
        db.commit()
        db.refresh(new_student)
        
        log_enrollment(request.student_id)
        
        return EnrollResponse(
            success=True,
            message="Student enrolled successfully",
            student_id=request.student_id
        )
        
    except Exception as e:
        db.rollback()
        return EnrollResponse(
            success=False,
            message=f"Enrollment failed: {str(e)}"
        )

