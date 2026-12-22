@echo off
rem Installs SH-812.vst3 (Falk Instruments) into the standard Windows VST3 folder.
rem Needs administrator rights (the folder is under Program Files).

net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Asking for administrator rights ...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

set "SRC=%~dp0SH-812.vst3"
set "DST=%CommonProgramFiles%\VST3\SH-812.vst3"

if not exist "%SRC%" (
    echo Can't find SH-812.vst3 next to this file. Unzip the whole archive first.
    pause
    exit /b 1
)

if not exist "%CommonProgramFiles%\VST3" mkdir "%CommonProgramFiles%\VST3"
if exist "%DST%" rmdir /s /q "%DST%"
xcopy "%SRC%" "%DST%\" /e /i /q /y >nul

echo.
echo Done! SH-812 is installed in:
echo   %DST%
echo.
echo Restart your DAW (Ableton Live, Reason ...). SH-812 is under Falk Instruments among the VST3 instruments.
echo.
pause
