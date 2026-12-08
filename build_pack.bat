@echo off
setlocal EnableExtensions

rem Build HC32L17X_Release with Keil, then pack the HEX with version + timestamp.
rem Usage: build_pack.bat          incremental build
rem        build_pack.bat -r       full rebuild

set "ROOT=%~dp0"
set "PROJ=%ROOT%v2.1\example\MDK\HC32L17X.uvprojx"
set "TARGET=HC32L17X_Release"
set "UV4=C:\Keil_v5\UV4\UV4.exe"
set "OUTDIR=%ROOT%v2.1\example\MDK\output\release"
set "LOG=%OUTDIR%\build_keil.log"
set "MODE=-b"

if /i "%~1"=="-r" set "MODE=-r"
if /i "%~1"=="--rebuild" set "MODE=-r"

if not exist "%UV4%" (
    echo [ERROR] UV4 not found: "%UV4%"
    exit /b 1
)
if not exist "%PROJ%" (
    echo [ERROR] Project not found: "%PROJ%"
    exit /b 1
)
if exist "%LOG%" del /q "%LOG%"

echo [BUILD] %MODE% %TARGET%
"%UV4%" %MODE% "%PROJ%" -t %TARGET% -j0 -o "%LOG%"
set "RC=%ERRORLEVEL%"
if %RC% GEQ 2 (
    echo [ERROR] Keil build failed, exit code %RC%
    if exist "%LOG%" type "%LOG%"
    exit /b %RC%
)

call "%ROOT%pack_hex.bat"
if errorlevel 1 exit /b 1

echo [DONE]
exit /b 0
