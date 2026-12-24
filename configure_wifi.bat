@echo off
cd /d "%~dp0"
if not exist ".venv\Scripts\python.exe" (
    echo [INFO] Virtual environment nahi mili. Pehle setup.bat run karein.
    pause
    exit /b 1
)
".venv\Scripts\python.exe" "%~dp0configure_wifi.py" %*
pause
