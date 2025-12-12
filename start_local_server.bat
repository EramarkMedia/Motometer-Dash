@echo off
setlocal

echo Starting a local web server for Motometer_Dash_...
echo.
echo This avoids browser restrictions that block access to embedded SVGs when opening via file://
echo.
echo Once started, open:
echo   http://localhost:8000/motometer_dash.html
echo.

REM Prefer the Windows launcher if available.
py -3 -m http.server 8000 >nul 2>&1
if %errorlevel% neq 0 (
  python -m http.server 8000 >nul 2>&1
  if %errorlevel% neq 0 (
    echo.
    echo Python not found. Falling back to built-in PowerShell server...
    echo.
    powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0start_local_server.ps1"
  )
)