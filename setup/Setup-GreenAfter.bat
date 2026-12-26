@echo off
REM THE GREEN AFTER - one-click setup launcher.
REM Runs the PowerShell setup script (build + optional asset bootstrap + editor launch).
REM Options are passed through:  Setup-GreenAfter.bat -AutoSetup -Launch
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Setup-GreenAfter.ps1" %*
echo.
pause
