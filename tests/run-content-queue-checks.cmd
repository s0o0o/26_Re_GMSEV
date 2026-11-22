@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0run-content-queue-checks.ps1"
exit /b %errorlevel%
