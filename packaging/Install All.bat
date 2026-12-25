@echo off
rem Installs every ijoli instruments plugin in the Plugins folder (VST3) into the standard Windows VST3 folder.
rem Needs administrator rights (the folder is under Program Files).
setlocal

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

set "DIR=%CommonProgramFiles%\VST3"
set "FAILED="
if not exist "%DIR%" mkdir "%DIR%"

echo ijoli instruments - installing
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
    echo Restart your DAW. They are under ijoli instruments among your VST3 plugins.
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
rem Move the old version aside first: Windows refuses while a DAW uses it, and then nothing is lost.
if exist "%DIR%\%~1.vst3.old" rmdir /s /q "%DIR%\%~1.vst3.old"
if exist "%DIR%\%~1.vst3" ren "%DIR%\%~1.vst3" "%~1.vst3.old"
if exist "%DIR%\%~1.vst3" (
    echo   %~1: FAILED, it is in use
    set FAILED=1
    exit /b
)
xcopy "%SRC%" "%DIR%\%~1.vst3\" /e /i /q /y >nul
if errorlevel 1 (
    rmdir /s /q "%DIR%\%~1.vst3"
    if exist "%DIR%\%~1.vst3.old" ren "%DIR%\%~1.vst3.old" "%~1.vst3"
    echo   %~1: FAILED
    set FAILED=1
) else (
    if exist "%DIR%\%~1.vst3.old" rmdir /s /q "%DIR%\%~1.vst3.old"
    echo   %~1: installed
)
exit /b
