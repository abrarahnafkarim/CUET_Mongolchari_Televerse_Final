"""
init_db.py
Database initialization script with sample data
Run this script to set up the database with test students and managers
"""

import sys
import os
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from database.database import engine, SessionLocal, init_database
from database.models import Base, Student, Manager
from utils.security import hash_password

def create_sample_data():
    """
    Create sample students and managers for testing
    """
    db = SessionLocal()
    
    try:
        print("\n=== Creating Sample Data ===\n")
        
        # Create manager accounts
        print("Creating managers...")
        manager1 = Manager(
            username="admin",
            pin_hash=hash_password("1234"),
            full_name="System Administrator",
            can_approve=True,
            can_enroll=True,
            can_view_logs=True
        )
        
        manager2 = Manager(
            username="manager",
            pin_hash=hash_password("5678"),
            full_name="Cafeteria Manager",
            can_approve=True,
            can_enroll=False,
            can_view_logs=True
        )
        
        db.add(manager1)
        db.add(manager2)
        print("  - Created 2 managers")
        
        # Create sample students
        print("\nCreating sample students...")
        
        students = [
            Student(
                student_id="STU001",
                name="Alice Johnson",
                email="alice@university.edu",
                rfid_uid="04A1B2C3D4E5",
                pin_hash=hash_password("1111"),
                is_active=True,
                plan_type="monthly",
                remaining_tokens=60
            ),
            Student(
                student_id="STU002",
                name="Bob Smith",
                email="bob@university.edu",
                rfid_uid="04F5E6D7C8B9",
                pin_hash=hash_password("2222"),
                is_active=True,
                plan_type="monthly",
                remaining_tokens=45
            ),
            Student(
                student_id="STU003",
                name="Charlie Brown",
                email="charlie@university.edu",
                rfid_uid="04112233445566",
                pin_hash=hash_password("3333"),
                is_active=True,
                plan_type="per-meal",
                remaining_tokens=20
            ),
            Student(
                student_id="STU004",
                name="Diana Prince",
                email="diana@university.edu",
                rfid_uid="04778899AABBCC",
                pin_hash=hash_password("4444"),
                is_active=True,
                plan_type="unlimited",
                remaining_tokens=999
            ),
            Student(
                student_id="STU005",
                name="Eve Torres",
                email="eve@university.edu",
                rfid_uid="04DDEEFF001122",
                pin_hash=hash_password("5555"),
                is_active=False,
                plan_type="monthly",
                remaining_tokens=0
            )
        ]
        
        for student in students:
            db.add(student)
        
        print(f"  - Created {len(students)} students")
        
        # Commit all changes
        db.commit()
        print("\n=== Sample Data Created Successfully! ===\n")
        
        # Print summary
        print("Summary:")
        print(f"  Managers: {db.query(Manager).count()}")
        print(f"  Students: {db.query(Student).count()}")
        print(f"  Active Students: {db.query(Student).filter(Student.is_active == True).count()}")
        
        print("\nTest Credentials:")
        print("  Manager Login: username='admin', PIN='1234'")
        print("  Student 1: RFID='04A1B2C3D4E5', PIN='1111'")
        print("  Student 2: RFID='04F5E6D7C8B9', PIN='2222'")
        print("  Student 3: RFID='04112233445566', PIN='3333'")
        print("  Student 4: RFID='04778899AABBCC', PIN='4444'")
        print("  Student 5 (Inactive): RFID='04DDEEFF001122', PIN='5555'")
        
    except Exception as e:
        print(f"Error creating sample data: {e}")
        db.rollback()
    finally:
        db.close()

def main():
    """
    Main initialization function
    """
    print("\n" + "="*60)
    print("IOTrix 2025 - Dining System Database Initialization")
    print("="*60 + "\n")
    
    # Initialize database (create tables)
    init_database()
    
    # Ask user if they want to create sample data
    response = input("\nCreate sample data? (y/n): ").lower().strip()
    
    if response == 'y':
        create_sample_data()
    else:
        print("Skipping sample data creation.")
    
    print("\n" + "="*60)
    print("Database initialization complete!")
    print("="*60 + "\n")

if __name__ == "__main__":
    main()

