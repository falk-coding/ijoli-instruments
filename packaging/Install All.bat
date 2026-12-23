@echo off
rem Installs every Falk Instruments plugin in the Plugins folder (VST3) into the standard Windows VST3 folder.
rem Needs administrator rights (the folder is under Program Files).
setlocal

net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Asking for administrator rights ...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

set "DIR=%CommonProgramFiles%\VST3"
set "FAILED="
if not exist "%DIR%" mkdir "%DIR%"

echo Falk Instruments - installing
echo.
if not exist "%~dp0Plugins\*.vst3" (
    echo   No plugins found. Unzip the whole archive first.
    set FAILED=1
)
for /d %%P in ("%~dp0Plugins\*.vst3") do call :one "%%~nP"
echo.
if defined FAILED (
    echo Something went wrong, see above. Close your DAW and try again.
) else (
    echo Done! The plugins are in %DIR%
    echo Restart your DAW. They are under Falk Instruments among your VST3 plugins.
)
echo.
pause
exit /b

:one
set "SRC=%~dp0Plugins\%~1.vst3"
if not exist "%SRC%" (
    echo   %~1: NOT FOUND. Unzip the whole archive first.
    set FAILED=1
    exit /b
)
if exist "%DIR%\%~1.vst3" rmdir /s /q "%DIR%\%~1.vst3"
xcopy "%SRC%" "%DIR%\%~1.vst3\" /e /i /q /y >nul
if errorlevel 1 (
    echo   %~1: FAILED
    set FAILED=1
) else (
    echo   %~1: installed
)
exit /b
