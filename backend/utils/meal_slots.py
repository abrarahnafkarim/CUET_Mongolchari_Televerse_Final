"""
meal_slots.py
Meal slot time window management and double-serving prevention
"""

from datetime import datetime, time, timedelta
from typing import Optional, List
from sqlalchemy.orm import Session
import sys
import os

sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from config import MEAL_SLOTS
from database.models import Transaction

def get_current_meal_slot() -> Optional[str]:
    """
    Get the current meal slot based on current time
    
    Returns:
        Meal slot name ("breakfast", "lunch", "dinner") or None if outside meal times
    """
    current_time = datetime.now().time()
    
    for slot_name, slot_times in MEAL_SLOTS.items():
        if slot_times["start"] <= current_time <= slot_times["end"]:
            return slot_name
    
    return None

def is_within_meal_time() -> bool:
    """
    Check if current time is within any meal slot
    
    Returns:
        True if within a meal time window
    """
    return get_current_meal_slot() is not None

def has_already_eaten_today(db: Session, student_id: int, meal_slot: Optional[str] = None) -> bool:
    """
    Check if student has already eaten in the current meal slot today
    
    Args:
        db: Database session
        student_id: Student database ID
        meal_slot: Specific meal slot to check (or current slot if None)
        
    Returns:
        True if student has already eaten in this meal slot today
    """
    if meal_slot is None:
        meal_slot = get_current_meal_slot()
    
    if meal_slot is None:
        return False  # Not in a meal slot
    
    # Check for APPROVED transactions in this meal slot today
    today_start = datetime.now().replace(hour=0, minute=0, second=0, microsecond=0)
    
    existing_transaction = db.query(Transaction).filter(
        Transaction.student_id == student_id,
        Transaction.meal_slot == meal_slot,
        Transaction.decision == "APPROVED",
        Transaction.timestamp >= today_start
    ).first()
    
    return existing_transaction is not None

def get_todays_meals(db: Session, student_id: int) -> List[str]:
    """
    Get list of meal slots the student has already eaten today
    
    Args:
        db: Database session
        student_id: Student database ID
        
    Returns:
        List of meal slot names
    """
    today_start = datetime.now().replace(hour=0, minute=0, second=0, microsecond=0)
    
    transactions = db.query(Transaction).filter(
        Transaction.student_id == student_id,
        Transaction.decision == "APPROVED",
        Transaction.timestamp >= today_start
    ).all()
    
    return [t.meal_slot for t in transactions if t.meal_slot]

def get_next_meal_slot() -> Optional[str]:
    """
    Get the next upcoming meal slot
    
    Returns:
        Next meal slot name or None if no more meals today
    """
    current_time = datetime.now().time()
    
    upcoming_slots = []
    for slot_name, slot_times in MEAL_SLOTS.items():
        if current_time < slot_times["start"]:
            upcoming_slots.append((slot_name, slot_times["start"]))
    
    if upcoming_slots:
        upcoming_slots.sort(key=lambda x: x[1])
        return upcoming_slots[0][0]
    
    return None

def format_meal_slot_time(meal_slot: str) -> str:
    """
    Get formatted time range for a meal slot
    
    Args:
        meal_slot: Meal slot name
        
    Returns:
        Formatted time range (e.g., "6:00 AM - 10:00 AM")
    """
    if meal_slot not in MEAL_SLOTS:
        return "Unknown"
    
    slot = MEAL_SLOTS[meal_slot]
    start = slot["start"].strftime("%I:%M %p").lstrip("0")
    end = slot["end"].strftime("%I:%M %p").lstrip("0")
    
    return f"{start} - {end}"

