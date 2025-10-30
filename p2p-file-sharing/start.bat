@echo off
echo Starting P2P File Sharing System...

REM Build the system
echo Building system...
make all
if %errorlevel% neq 0 (
    echo Build failed! Please check dependencies.
    pause
    exit /b 1
)

REM Start tracker in background
echo Starting tracker server...
start "Tracker Server" cmd /k "bin\tracker.exe 8080"

REM Wait a moment
timeout /t 3 /nobreak >nul

REM Start web interface
echo Starting web interface...
cd web-frontend
start "Web Interface" cmd /k "python -m http.server 3000"

REM Wait a moment
timeout /t 2 /nobreak >nul

REM Open browser
echo Opening web interface...
start http://localhost:3000

echo System started successfully!
echo Tracker: http://localhost:8080
echo Web Interface: http://localhost:3000
echo.
echo Press any key to stop the system...
pause >nul

REM Stop processes
taskkill /f /im tracker.exe 2>nul
taskkill /f /im python.exe 2>nul
echo System stopped.
