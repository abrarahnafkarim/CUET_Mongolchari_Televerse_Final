"""
manager.py
Manager authentication and dashboard endpoints
"""

from fastapi import APIRouter, Depends, HTTPException, Request
from sqlalchemy.orm import Session
from pydantic import BaseModel
from typing import List, Optional
from datetime import datetime
import sys
import os

sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from database.database import get_db
from database.models import Manager, Transaction, Student
from utils.security import verify_password
from utils.logging_helper import log_manager_login

router = APIRouter()

# ============================================================================
# REQUEST/RESPONSE MODELS
# ============================================================================

class ManagerLoginRequest(BaseModel):
    pin: str

class ManagerLoginResponse(BaseModel):
    success: bool
    username: Optional[str] = None
    message: Optional[str] = None

class TransactionItem(BaseModel):
    id: int
    session_id: str
    timestamp: str
    student_id: Optional[str] = None
    student_name: Optional[str] = None
    decision: str
    reason: str
    meal_slot: Optional[str] = None
    remaining_tokens: Optional[int] = None
    factors_matched: int

class TransactionsResponse(BaseModel):
    transactions: List[TransactionItem]
    total_count: int

# ============================================================================
# MANAGER LOGIN
# ============================================================================

@router.post("/manager-login", response_model=ManagerLoginResponse)
async def manager_login(
    request: ManagerLoginRequest,
    http_request: Request,
    db: Session = Depends(get_db)
):
    """
    Authenticate a manager
    """
    
    # Get client IP
    client_ip = http_request.client.host if http_request.client else None
    
    # Find manager by PIN
    managers = db.query(Manager).all()
    
    for manager in managers:
        if verify_password(request.pin, manager.pin_hash):
            # Update last login
            manager.last_login = datetime.utcnow()
            db.commit()
            
            log_manager_login(manager.username, True, client_ip)
            
            return ManagerLoginResponse(
                success=True,
                username=manager.username,
                message="Login successful"
            )
    
    log_manager_login("unknown", False, client_ip)
    
    return ManagerLoginResponse(
        success=False,
        message="Invalid PIN"
    )

# ============================================================================
# GET RECENT TRANSACTIONS
# ============================================================================

@router.get("/transactions/recent", response_model=TransactionsResponse)
async def get_recent_transactions(
    limit: int = 50,
    db: Session = Depends(get_db)
):
    """
    Get recent verification transactions
    """
    
    # Query transactions with student info
    transactions = db.query(Transaction).order_by(
        Transaction.timestamp.desc()
    ).limit(limit).all()
    
    # Convert to response format
    transaction_items = []
    for trans in transactions:
        student_id = None
        student_name = None
        
        if trans.student_id:
            student = db.query(Student).filter(Student.id == trans.student_id).first()
            if student:
                student_id = student.student_id
                student_name = student.name
        
        transaction_items.append(TransactionItem(
            id=trans.id,
            session_id=trans.session_id,
            timestamp=trans.timestamp.isoformat(),
            student_id=student_id,
            student_name=student_name,
            decision=trans.decision,
            reason=trans.reason,
            meal_slot=trans.meal_slot,
            remaining_tokens=trans.remaining_tokens,
            factors_matched=trans.factors_matched
        ))
    
    total_count = db.query(Transaction).count()
    
    return TransactionsResponse(
        transactions=transaction_items,
        total_count=total_count
    )

# ============================================================================
# GET SYSTEM STATISTICS
# ============================================================================

class SystemStats(BaseModel):
    total_students: int
    active_students: int
    today_approved: int
    today_denied: int
    today_suspicious: int

@router.get("/stats", response_model=SystemStats)
async def get_system_stats(db: Session = Depends(get_db)):
    """
    Get system statistics for dashboard
    """
    
    # Count students
    total_students = db.query(Student).count()
    active_students = db.query(Student).filter(Student.is_active == True).count()
    
    # Count today's transactions
    today_start = datetime.now().replace(hour=0, minute=0, second=0, microsecond=0)
    
    today_approved = db.query(Transaction).filter(
        Transaction.decision == "APPROVED",
        Transaction.timestamp >= today_start
    ).count()
    
    today_denied = db.query(Transaction).filter(
        Transaction.decision == "DENIED",
        Transaction.timestamp >= today_start
    ).count()
    
    # Count suspicious attempts (low factor matches)
    today_suspicious = db.query(Transaction).filter(
        Transaction.factors_matched < 2,
        Transaction.timestamp >= today_start
    ).count()
    
    return SystemStats(
        total_students=total_students,
        active_students=active_students,
        today_approved=today_approved,
        today_denied=today_denied,
        today_suspicious=today_suspicious
    )

