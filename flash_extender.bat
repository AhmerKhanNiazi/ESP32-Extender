@echo off
cd /d "%~dp0"
".venv\Scripts\python.exe" flash_extender.py %*
pause
