@echo off
rem Installs SH-812.vst3 (ijoli instruments) into the standard Windows VST3 folder.
rem Needs administrator rights (the folder is under Program Files).

fltmc >nul 2>&1
if errorlevel 1 (
    echo Asking for administrator rights ...
    set "SELF=%~f0"
    powershell -NoProfile -Command "try { Start-Process -FilePath $env:SELF -Verb RunAs -ErrorAction Stop } catch { exit 1 }"
    if errorlevel 1 (
        echo.
        echo Nothing was installed. Run this file again and answer Yes to the administrator prompt.
        pause
    )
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
rem Move the old version aside first: Windows refuses while a DAW uses it, and then nothing is lost.
if exist "%DST%.old" rmdir /s /q "%DST%.old"
if exist "%DST%" ren "%DST%" "SH-812.vst3.old"
if exist "%DST%" (
    echo.
    echo FAILED. SH-812 is in use. Close your DAW and run this file again.
    pause
    exit /b 1
)
xcopy "%SRC%" "%DST%\" /e /i /q /y >nul
if errorlevel 1 (
    rmdir /s /q "%DST%"
    if exist "%DST%.old" ren "%DST%.old" "SH-812.vst3"
    echo.
    echo FAILED. The copy did not work. Check that the disk is not full and try again.
    pause
    exit /b 1
)
if exist "%DST%.old" rmdir /s /q "%DST%.old"

echo.
echo Done! SH-812 is installed in:
echo   %DST%
echo.
echo Restart your DAW (Ableton Live, Reason ...). SH-812 is under ijoli instruments among the VST3 instruments.
echo.
pause
