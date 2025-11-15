@echo off
REM Build script for CAST-128 CLI utility (Windows)

echo ========================================
echo CAST-128 CLI Utility - Build Script
echo ========================================
echo.

REM Check if GCC is available
where gcc >nul 2>nul
if %errorlevel% neq 0 (
    echo ERROR: GCC not found in PATH!
    echo Please install MinGW or TDM-GCC
    echo.
    pause
    exit /b 1
)

echo Cleaning previous build...
if exist *.o del /Q *.o 2>nul
if exist cast128.exe del /Q cast128.exe 2>nul

echo.
echo Compiling Cast128.c...
gcc -O2 -Wall -Wextra -c Cast128.c -o Cast128.o
if %errorlevel% neq 0 (
    echo ERROR: Failed to compile Cast128.c
    pause
    exit /b 1
)

echo Compiling cast128_cli.c...
gcc -O2 -Wall -Wextra -c cast128_cli.c -o cast128_cli.o
if %errorlevel% neq 0 (
    echo ERROR: Failed to compile cast128_cli.c
    pause
    exit /b 1
)

echo Linking...
gcc Cast128.o cast128_cli.o -o cast128.exe
if %errorlevel% neq 0 (
    echo ERROR: Failed to link
    pause
    exit /b 1
)

echo.
echo ========================================
echo BUILD SUCCESSFUL!
echo ========================================
echo Executable: cast128.exe
echo.
echo To test:
echo   cast128.exe -h
echo.
pause

