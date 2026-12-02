@echo off
setlocal
title Versovahti - USB-paivitys
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Paivita.ps1"
set "result=%errorlevel%"
echo.
if not "%result%"=="0" echo Paivitys EI valmistunut onnistuneesti. Lue ylla oleva ilmoitus.
pause
exit /b %result%
