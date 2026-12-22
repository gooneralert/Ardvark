@echo off
rem ============================================================
rem  updater.bat - downloads the latest Ardvark release
rem  Runs updater.ps1 (next to this file). It downloads the newest
rem  Ardvark.exe from GitHub Releases, installs it in this folder,
rem  installs the fonts and assets, and creates Ardvark.lnk.
rem  No source download and no build.
rem ============================================================
setlocal
cd /d "%~dp0"

powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0updater.ps1"
if errorlevel 1 goto :failed

echo.
echo [+] Update complete.
pause
endlocal
exit /b 0

:failed
echo [!] Updater failed.
pause
endlocal
exit /b 1
