@echo off
rem Stop everything started by 2_Start.bat
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Scripts\Stop.ps1"
echo.
pause
