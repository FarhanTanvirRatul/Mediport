@echo off
setlocal
title Mediport - Direct Build and Run
cd /d "%~dp0"

echo ================================================
echo             MEDIPORT - BUILD AND RUN
echo ================================================
echo.

where gcc >nul 2>nul
if errorlevel 1 (
    echo ERROR: GCC was not found in PATH.
    echo In Code::Blocks, check Settings ^> Compiler ^> Toolchain executables.
    echo.
    pause
    exit /b 1
)

echo [1/2] Building all four C source files...
gcc -std=c99 -Wall -Wextra -O0 -g -static-libgcc -mconsole system_module.c customer_module.c pharmacy_module.c md5.c -o Mediport.exe
if errorlevel 1 (
    echo.
    echo BUILD FAILED. The compiler messages above show the cause.
    echo.
    pause
    exit /b 1
)

if not exist "%~dp0Mediport.exe" (
    echo ERROR: Mediport.exe was not created.
    pause
    exit /b 1
)

echo.
echo [2/2] Build successful. Starting Mediport directly...
echo (This bypasses the Code::Blocks console runner.)
echo.
timeout /t 2 /nobreak >nul
"%~dp0Mediport.exe"
set APP_EXIT=%ERRORLEVEL%
echo.
echo Mediport exit code: %APP_EXIT%
echo.
pause
exit /b %APP_EXIT%
