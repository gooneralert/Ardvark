@echo off
rem ============================================================
rem  release.bat - build Ardvark and publish it as a GitHub release
rem
rem  Usage: release.bat [version]
rem    version : release version without the "v" (example: 1.2.0)
rem              Default: v1.0.<number of commits>
rem
rem  What it does:
rem    1. Builds src\jewsploit.sln (Release x64) with MSBuild.
rem    2. Stages Ardvark.exe and assets.zip (the assets + fonts folders).
rem    3. Creates a GitHub release with the GitHub CLI (gh) and uploads:
rem         Ardvark.exe, assets.zip, updater.bat, updater.ps1
rem
rem  Users install with install.bat and update with updater.bat.
rem  Needs: Visual Studio with the C++ workload, GitHub CLI logged in.
rem ============================================================
setlocal
cd /d "%~dp0"

set "REPO=gooneralert/Ardvark"
set "ROOT=%~dp0"
set "CONFIG=Release"
set "PLATFORM=x64"
set "RELEASE_DIR=%ROOT%src\x64\Release"
set "STAGE=%TEMP%\ardvark_release"

rem ---- Version tag ----
set "TAG=%~1"
if defined TAG goto :have_tag

set "COMMITS="
for /f "usebackq delims=" %%i in (`git rev-list --count HEAD 2^>nul`) do set "COMMITS=%%i"
if defined COMMITS set "TAG=v1.0.%COMMITS%"
if defined TAG goto :have_tag

for /f "usebackq delims=" %%i in (`powershell -NoProfile -Command "Get-Date -Format yyyy.MM.dd-HHmm"`) do set "TAG=v%%i"

:have_tag
if /i not "%TAG:~0,1%"=="v" set "TAG=v%TAG%"
echo [*] Release tag: %TAG%

rem ---- Check the GitHub CLI ----
where gh >nul 2>nul
if errorlevel 1 goto :no_gh
gh auth status >nul 2>nul
if errorlevel 1 goto :no_auth

rem ---- Locate Visual Studio and set up the build environment ----
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :no_vs
set "VSINSTALL="
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"
if not defined VSINSTALL goto :no_vs

echo [*] Setting up the MSBuild / VC environment...
call "%VSINSTALL%\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul 2>nul
if errorlevel 1 goto :build_failed

rem ---- Build Release x64 ----
echo [*] Building Ardvark: %CONFIG% %PLATFORM%...
msbuild "%ROOT%src\jewsploit.sln" /m /p:Configuration=%CONFIG% /p:Platform=%PLATFORM% /v:minimal
if errorlevel 1 goto :build_failed
if not exist "%RELEASE_DIR%\jewsploit.exe" goto :build_failed
echo [+] Build complete.

rem ---- Stage the release files ----
echo [*] Staging release files...
if exist "%STAGE%" rmdir /S /Q "%STAGE%"
mkdir "%STAGE%"
copy /Y "%RELEASE_DIR%\jewsploit.exe" "%STAGE%\Ardvark.exe" >nul
if errorlevel 1 goto :stage_failed

powershell -NoProfile -Command "Compress-Archive -Path '%RELEASE_DIR%\assets','%RELEASE_DIR%\fonts' -DestinationPath '%STAGE%\assets.zip' -Force"
if errorlevel 1 goto :stage_failed
if not exist "%STAGE%\assets.zip" goto :stage_failed

rem ---- Create the GitHub release ----
echo [*] Creating GitHub release %TAG% on %REPO%...
gh release create "%TAG%" "%STAGE%\Ardvark.exe" "%STAGE%\assets.zip" "%ROOT%updater.bat" "%ROOT%updater.ps1" -R "%REPO%" --title "Ardvark %TAG%" --notes "Ardvark %TAG% for Windows x64. Run install.bat to install, or run updater.bat to update." --latest
if errorlevel 1 goto :release_failed

rmdir /S /Q "%STAGE%" 2>nul
echo.
echo [+] Release %TAG% is live:
echo     https://github.com/%REPO%/releases/tag/%TAG%
echo.
pause
endlocal
exit /b 0

:no_gh
echo [!] GitHub CLI (gh) was not found. Install it from https://cli.github.com/ and run "gh auth login".
goto :fail

:no_auth
echo [!] GitHub CLI is not logged in. Run: gh auth login
goto :fail

:no_vs
echo [!] Visual Studio with the C++ workload was not found.
goto :fail

:build_failed
echo [!] Build failed.
goto :fail

:stage_failed
echo [!] Could not stage the release files.
if exist "%STAGE%" rmdir /S /Q "%STAGE%" 2>nul
goto :fail

:release_failed
echo [!] Could not create the GitHub release.
echo     If release %TAG% already exists, pass a new version: release.bat 1.0.2
if exist "%STAGE%" rmdir /S /Q "%STAGE%" 2>nul
goto :fail

:fail
echo.
pause
endlocal
exit /b 1
