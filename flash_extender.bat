@echo off
cd /d "%~dp0"
if not exist ".venv\Scripts\python.exe" (
    echo [INFO] Virtual environment nahi mili. Pehle setup.bat run kar rahe hain...
    call "%~dp0setup.bat"
    if errorlevel 1 exit /b 1
)
".venv\Scripts\python.exe" "%~dp0flash_extender.py" %*
pause
