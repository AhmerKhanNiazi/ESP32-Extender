@echo off
cd /d "%~dp0"
if not exist ".venv\Scripts\python.exe" (
    echo [INFO] Creating Python virtual environment...
    py -3 -m venv ".venv" 2>nul
    if errorlevel 1 python -m venv ".venv"
    if errorlevel 1 (
        echo [ERROR] Python 3 nahi mila. Python 3 install karein aur dubara try karein.
        pause
        exit /b 1
    )
)
echo [INFO] Installing dependencies from requirements.txt...
".venv\Scripts\python.exe" -m pip install --upgrade pip -r "%~dp0requirements.txt"
if errorlevel 1 (
    echo [ERROR] Package install fail hua. Internet connection check karein.
    pause
    exit /b 1
)
echo [INFO] Verifying esptool...
".venv\Scripts\python.exe" -m esptool version
echo [OK] Setup complete! Ab start_ui.bat, flash_extender.bat, ya configure_wifi.bat run karein.
pause
