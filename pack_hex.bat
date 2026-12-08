@echo off
setlocal EnableExtensions EnableDelayedExpansion

rem Copy the Keil HEX to a name containing sw_ver and the HEX build timestamp.

set "ROOT=%~dp0"
set "OUTDIR=%ROOT%v2.1\example\MDK\output\release"
set "HEX=%OUTDIR%\Russia_USM_Direct_UZ.hex"
set "SRC=%ROOT%v2.1\example\server\params_data.c"

if not exist "%HEX%" (
    echo [ERROR] HEX not found: "%HEX%"
    exit /b 1
)
if not exist "%SRC%" (
    echo [ERROR] Source not found: "%SRC%"
    exit /b 1
)

set "VER="
for /f "tokens=2 delims==," %%a in ('findstr /c:".sw_ver" "%SRC%"') do (
    if not defined VER set "VER=%%a"
)
if not defined VER (
    echo [ERROR] sw_ver not found in "%SRC%"
    exit /b 1
)

set /a VER=%VER%
if %VER% LSS 0 (
    echo [ERROR] Invalid sw_ver: %VER%
    exit /b 1
)
set /a MAJOR=VER/100
set /a MINOR=(VER%%100)/10
set /a PATCH=VER%%10

for /f "usebackq delims=" %%t in (`powershell -NoProfile -Command "(Get-Item -LiteralPath '%HEX%').LastWriteTime.ToString('yyyyMMdd_HHmmss')"`) do set "TS=%%t"
if not defined TS (
    echo [ERROR] Failed to get HEX timestamp
    exit /b 1
)

set "NEW=%OUTDIR%\Russia_USM_Direct_UZ_V%MAJOR%.%MINOR%.%PATCH%_%TS%.hex"
copy /y "%HEX%" "%NEW%" >nul
if errorlevel 1 (
    echo [ERROR] Failed to copy HEX
    exit /b 1
)

echo [OK] %NEW%
exit /b 0
