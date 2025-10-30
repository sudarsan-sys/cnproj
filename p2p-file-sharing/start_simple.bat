@echo off
echo ========================================
echo   P2P File Sharing System Startup
echo ========================================
echo.

REM Check if we're in the right directory
if not exist "web-frontend\index.html" (
    echo Error: Please run this script from the p2p-file-sharing directory
    pause
    exit /b 1
)

echo Step 1: Building the system...
make all
if %errorlevel% neq 0 (
    echo.
    echo Build failed! Trying alternative build method...
    echo Please ensure you have:
    echo - C++ compiler (g++ or Visual Studio)
    echo - Make utility
    echo - OpenSSL libraries
    echo.
    pause
    exit /b 1
)

echo.
echo Step 2: Starting tracker server...
start "P2P Tracker" cmd /k "bin\tracker.exe 8080"
echo Tracker starting on port 8080...

echo.
echo Step 3: Starting web interface...
cd web-frontend
start "P2P Web Interface" cmd /k "python -m http.server 3000"
echo Web interface starting on port 3000...

echo.
echo Step 4: Opening web browser...
timeout /t 3 /nobreak >nul
start http://localhost:3000

echo.
echo ========================================
echo   System Started Successfully!
echo ========================================
echo.
echo Tracker Server: http://localhost:8080
echo Web Interface: http://localhost:3000
echo.
echo Instructions:
echo 1. Follow the visual flowchart in the web interface
echo 2. Click each step to set up your P2P client
echo 3. Upload and download files through the interface
echo.
echo Press any key to stop the system...
pause >nul

echo.
echo Stopping system...
taskkill /f /im tracker.exe 2>nul
taskkill /f /im python.exe 2>nul
echo System stopped.
pause
