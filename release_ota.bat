@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"

if not exist "firmware_src\VERSION" (
    echo [ERROR] firmware_src\VERSION not found.
    pause
    exit /b 1
)

set /p CUR_VER=<"firmware_src\VERSION"
for /f "tokens=* delims= " %%a in ("%CUR_VER%") do set "CUR_VER=%%a"

for /f "tokens=1,2,3 delims=." %%a in ("%CUR_VER%") do (
    set "MAJ=%%a"
    set "MIN=%%b"
    set /a "PAT=%%c + 1"
)
set "NEXT_VER=%MAJ%.%MIN%.%PAT%"

echo ==================================================
echo   ESP32 Extender - 1-Click OTA Release Publisher
echo ==================================================
echo   Current VERSION : %CUR_VER%
echo   Next VERSION    : %NEXT_VER%
echo ==================================================
echo.
set "USER_VER="
set /p "USER_VER=Press ENTER for %NEXT_VER% or type version (e.g. 2.6.5): "
if not "%USER_VER%"=="" set "NEXT_VER=%USER_VER%"

set "TEMP_LOGIN=N"
set /p "TEMP_LOGIN=Shared/Lab PC? Wipe GitHub login right after push? (Y/N): "

echo.
echo Will bump firmware_src\VERSION to %NEXT_VER% and push to origin/main.
set /p "CONFIRM=Continue? (Y/N): "
if /i not "%CONFIRM%"=="Y" (
    echo Cancelled.
    pause
    exit /b 0
)

> "firmware_src\VERSION" echo %NEXT_VER%

git add firmware_src/VERSION
if errorlevel 1 goto :err

set "GIT_ID="
git config user.name >nul 2>&1
if errorlevel 1 set "GIT_ID=-c user.name=AhmerKhanNiazi -c user.email=AhmerKhanNiazi@users.noreply.github.com"

git %GIT_ID% commit -m "chore: release firmware v%NEXT_VER%"
if errorlevel 1 goto :err

git push origin main
set "PUSH_ERR=%errorlevel%"

if /i "%TEMP_LOGIN%"=="Y" (
    (
        echo protocol=https
        echo host=github.com
    ) | git credential reject >nul 2>&1
    echo [SECURITY] Temporary GitHub credentials cleared from this PC.
)

if not "%PUSH_ERR%"=="0" goto :err

echo.
echo [OK] Pushed v%NEXT_VER% to GitHub!
echo Wait ~3 minutes for GitHub Actions to finish building:
echo   https://github.com/AhmerKhanNiazi/ESP32-Extender/actions
echo.
echo Then open http://192.168.4.1/config, click Check Online, then Auto-Update Online!
pause
exit /b 0

:err
echo.
echo [ERROR] Git commit/push failed. Check your git status/internet.
pause
exit /b 1
