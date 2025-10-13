@echo off
:: cache_clean.cmd - System Cleanup and GLCache Removal Script
:: Requires Administrator privileges

:: Check for admin rights
openfiles >nul 2>&1
if %errorlevel% neq 0 (
    echo This script must be run as Administrator.
    pause
    exit /b 1
)

setlocal enabledelayedexpansion

:: Set report file
set "REPORT=%~dp0cache_clean_report.txt"
echo Cleanup Report - %DATE% %TIME% > "%REPORT%"
echo. >> "%REPORT%"

:: Function to delete files and log
:DeleteAndLog
set "TARGET=%~1"
if exist "%TARGET%" (
    echo Deleting: "%TARGET%" >> "%REPORT%"
    del /f /s /q "%TARGET%" >> "%REPORT%" 2>&1
    rd /s /q "%TARGET%" >> "%REPORT%" 2>&1
)
goto :eof

:: General Cleanup
echo Running general cleanup...
echo Running cleanmgr... >> "%REPORT%"
cleanmgr /sagerun:1 >> "%REPORT%" 2>&1

:: Defrag all drives
echo Running disk defrag...
for %%D in (C D E F G H I J K L M N O P Q R S T U V W X Y Z) do (
    if exist "%%D:\" (
        echo Defragmenting drive %%D: >> "%REPORT%"
        defrag %%D: /U /V >> "%REPORT%" 2>&1
    )
)

:: Clear general temp locations
echo Clearing temp folders...
for %%T in ("%TEMP%" "%TMP%" "%SystemRoot%\Temp" "%USERPROFILE%\AppData\Local\Temp") do (
    if exist "%%T" (
        echo Clearing %%T >> "%REPORT%"
        del /f /s /q "%%T\*" >> "%REPORT%" 2>&1
        for /d %%F in ("%%T\*") do (
            rd /s /q "%%F" >> "%REPORT%" 2>&1
        )
    )
)

:: Clear NVIDIA cache locations
echo Clearing NVIDIA cache...
set "NVCACHE1=%LOCALAPPDATA%\NVIDIA\DXCache"
set "NVCACHE2=%LOCALAPPDATA%\NVIDIA\GLCache"
set "NVCACHE3=%ProgramData%\NVIDIA Corporation\NV_Cache"
for %%N in ("%NVCACHE1%" "%NVCACHE2%" "%NVCACHE3%") do (
    if exist "%%N" (
        echo Clearing %%N >> "%REPORT%"
        del /f /s /q "%%N\*" >> "%REPORT%" 2>&1
        for /d %%F in ("%%N\*") do (
            rd /s /q "%%F" >> "%REPORT%" 2>&1
        )
    )
)

:: Prompt for Call of Duty location
set "CODPATH="
set /p CODPATH=Enter your Call of Duty installation folder (e.g. C:\Games\CallOfDuty): 
if not exist "%CODPATH%" (
    echo Invalid path. Skipping GLCache removal. >> "%REPORT%"
    goto End
)

set "GLCACHE=%CODPATH%\GLCache"
if exist "%GLCACHE%" (
    echo Deleting Call of Duty GLCache at "%GLCACHE%" >> "%REPORT%"
    del /f /s /q "%GLCACHE%\*" >> "%REPORT%" 2>&1
    for /d %%F in ("%GLCACHE%\*") do (
        rd /s /q "%%F" >> "%REPORT%" 2>&1
    )
    rd /s /q "%GLCACHE%" >> "%REPORT%" 2>&1
) else (
    echo No GLCache folder found at "%GLCACHE%" >> "%REPORT%"
)

:End
echo.
echo Cleanup complete. See "%REPORT%" for details.
pause