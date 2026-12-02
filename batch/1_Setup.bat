@echo off
rem Environment check + local database setup (run once)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Scripts\Setup.ps1"
echo.
pause
