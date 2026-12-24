@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "PS=%ProgramFiles%\PowerShell\7\pwsh.exe"
if exist "%PS%" goto run
set "PS=%LOCALAPPDATA%\Microsoft\WindowsApps\pwsh.exe"
if exist "%PS%" goto run
set "PS=%~dp0build\tools\powershell\pwsh.exe"
if exist "%PS%" goto run
where pwsh.exe >nul 2>nul
if not errorlevel 1 (
  set "PS=pwsh.exe"
  goto run
)
if /i not "%PROCESSOR_ARCHITECTURE%"=="AMD64" goto failed
echo The editor and build tools need PowerShell 7.
choice /M "Download and verify a portable copy from Microsoft in this folder"
if errorlevel 2 exit /b 1
if not exist "%~dp0build\tools" mkdir "%~dp0build\tools"
set "DST=%~dp0build\tools\pwsh-%RANDOM%-%RANDOM%"
if exist "%DST%" goto failed
if exist "%DST%.zip" goto failed
"%SystemRoot%\System32\curl.exe" -fsSL --retry 2 "https://github.com/PowerShell/PowerShell/releases/download/v7.7.1/PowerShell-7.7.1-win-x64.zip" -o "%DST%.zip"
if errorlevel 1 goto failed
"%SystemRoot%\System32\certutil.exe" -hashfile "%DST%.zip" SHA256 | "%SystemRoot%\System32\findstr.exe" /i /x "8f4c3878c8da9a5a599c23294fd585ab3c4269a4ec140cf18b7904cdca132a48" >nul
if errorlevel 1 goto failed
mkdir "%DST%" || goto failed
"%SystemRoot%\System32\tar.exe" -xf "%DST%.zip" -C "%DST%"
if errorlevel 1 goto failed
ren "%DST%" powershell || goto failed
if not exist "%PS%" goto failed
:run
"%PS%" -NoLogo -NoProfile -STA -File "%~dp0Setup.ps1"
if errorlevel 1 goto failed
pause
exit /b 0
:failed
echo Setup stopped. Read the error above before continuing.
pause
exit /b 1
