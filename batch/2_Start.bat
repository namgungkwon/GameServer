@echo off
rem Start Redis, LoginServer, GameServer and DummyClient
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Scripts\Start.ps1"
echo.
pause
