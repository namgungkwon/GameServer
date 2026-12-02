@echo off
rem Build from source (Release x64). Not needed when using the release zip.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Scripts\Build.ps1"
echo.
pause
