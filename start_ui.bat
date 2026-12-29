@echo off
cd /d "%~dp0"
if not exist ".venv\Scripts\python.exe" (
    echo [INFO] Virtual environment not found. Running setup.bat first...
    call "%~dp0setup.bat"
    if errorlevel 1 exit /b 1
)
echo [INFO] Starting ESP32 Wi-Fi Extender Workbench at http://127.0.0.1:8787 ...
start "" /b cmd /c "timeout /t 2 /nobreak >nul && start http://127.0.0.1:8787"
".venv\Scripts\python.exe" -m uvicorn workbench_server:app --host 127.0.0.1 --port 8787
pause
