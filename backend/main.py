"""
main.py
IOTrix 2025 - Tokenless Dining System Backend
FastAPI application entry point
"""

from fastapi import FastAPI, Request
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles
from fastapi.responses import HTMLResponse
import os

# Import configuration
from config import HOST, PORT, DEBUG, CORS_ORIGINS

# Import database initialization
from database.database import init_database

# Import API routers
from api.verify import router as verify_router
from api.enrollment import router as enrollment_router
from api.manager import router as manager_router

# ============================================================================
# CREATE FASTAPI APP
# ============================================================================

app = FastAPI(
    title="IOTrix 2025 - Dining System API",
    description="Tokenless dining management system backend",
    version="1.0.0",
    debug=DEBUG
)

# ============================================================================
# CORS MIDDLEWARE
# ============================================================================

app.add_middleware(
    CORSMiddleware,
    allow_origins=CORS_ORIGINS,
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# ============================================================================
# INITIALIZE DATABASE
# ============================================================================

@app.on_event("startup")
async def startup_event():
    """
    Initialize database on startup
    """
    print("\n" + "="*60)
    print("IOTrix 2025 - Dining System Backend")
    print("="*60 + "\n")
    
    # Initialize database
    init_database()
    
    print(f"\nServer starting on http://{HOST}:{PORT}")
    print(f"Manager Dashboard: http://{HOST}:{PORT}/static/index.html")
    print("\nAPI Documentation: http://{HOST}:{PORT}/docs")
    print("="*60 + "\n")

# ============================================================================
# INCLUDE API ROUTERS
# ============================================================================

app.include_router(verify_router, prefix="/api", tags=["Verification"])
app.include_router(enrollment_router, prefix="/api", tags=["Enrollment"])
app.include_router(manager_router, prefix="/api", tags=["Manager"])

# ============================================================================
# STATIC FILES (Manager Web UI)
# ============================================================================

# Mount static files directory
static_dir = os.path.join(os.path.dirname(__file__), "static")
if os.path.exists(static_dir):
    app.mount("/static", StaticFiles(directory=static_dir), name="static")

# ============================================================================
# ROOT ENDPOINT
# ============================================================================

@app.get("/", response_class=HTMLResponse)
async def root():
    """
    Root endpoint - displays welcome message
    """
    html_content = """
    <!DOCTYPE html>
    <html>
    <head>
        <title>IOTrix 2025 - Dining System</title>
        <style>
            body {
                font-family: Arial, sans-serif;
                max-width: 800px;
                margin: 50px auto;
                padding: 20px;
                background-color: #f5f5f5;
            }
            .container {
                background-color: white;
                padding: 30px;
                border-radius: 10px;
                box-shadow: 0 2px 10px rgba(0,0,0,0.1);
            }
            h1 {
                color: #2c3e50;
                border-bottom: 3px solid #3498db;
                padding-bottom: 10px;
            }
            .status {
                background-color: #d4edda;
                color: #155724;
                padding: 15px;
                border-radius: 5px;
                margin: 20px 0;
            }
            .links {
                margin-top: 20px;
            }
            .links a {
                display: inline-block;
                background-color: #3498db;
                color: white;
                padding: 10px 20px;
                text-decoration: none;
                border-radius: 5px;
                margin-right: 10px;
                margin-bottom: 10px;
            }
            .links a:hover {
                background-color: #2980b9;
            }
            .info {
                background-color: #d1ecf1;
                color: #0c5460;
                padding: 15px;
                border-radius: 5px;
                margin: 20px 0;
            }
        </style>
    </head>
    <body>
        <div class="container">
            <h1>🍽️ IOTrix 2025 - Tokenless Dining System</h1>
            
            <div class="status">
                ✅ Backend server is running successfully!
            </div>
            
            <div class="info">
                <h3>System Information</h3>
                <p><strong>Version:</strong> 1.0.0</p>
                <p><strong>Purpose:</strong> Tokenless dining management with multi-factor authentication</p>
                <p><strong>Features:</strong> Face recognition, RFID, PIN verification, double-serving prevention</p>
            </div>
            
            <div class="links">
                <h3>Quick Links</h3>
                <a href="/docs" target="_blank">📖 API Documentation</a>
                <a href="/static/index.html" target="_blank">👨‍💼 Manager Dashboard</a>
                <a href="/api/stats" target="_blank">📊 System Statistics</a>
            </div>
            
            <div class="info">
                <h3>API Endpoints</h3>
                <ul>
                    <li><code>POST /api/verify</code> - Student verification</li>
                    <li><code>POST /api/enroll-student</code> - Enroll new student</li>
                    <li><code>POST /api/manager-login</code> - Manager authentication</li>
                    <li><code>GET /api/transactions/recent</code> - Recent transactions</li>
                    <li><code>GET /api/stats</code> - System statistics</li>
                </ul>
            </div>
        </div>
    </body>
    </html>
    """
    return HTMLResponse(content=html_content)

# ============================================================================
# HEALTH CHECK
# ============================================================================

@app.get("/health")
async def health_check():
    """
    Health check endpoint
    """
    return {
        "status": "healthy",
        "service": "IOTrix 2025 Dining System",
        "version": "1.0.0"
    }

# ============================================================================
# RUN SERVER
# ============================================================================

if __name__ == "__main__":
    import uvicorn
    uvicorn.run(
        "main:app",
        host=HOST,
        port=PORT,
        reload=DEBUG
    )

