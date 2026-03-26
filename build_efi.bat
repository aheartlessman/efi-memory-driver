@echo off
REM ========================================================
REM  EFI Memory Driver - Build Script for EDK2
REM ========================================================
REM 
REM  Prerequisites:
REM  1. EDK2 cloned and submodules initialized
REM  2. NASM installed and in PATH
REM  3. Visual Studio 2019/2022 with C++ tools
REM  4. Python 3.x for EDK2 build
REM
REM  Usage:
REM    1. Copy this folder to edk2/ directory
REM    2. Run: edksetup.bat
REM    3. Run: build_efi.bat
REM ========================================================

echo ========================================
echo   EFI Memory Driver Build Script
echo ========================================
echo.

REM Check if we're in EDK2 environment
if "%EDK_TOOLS_PATH%"=="" (
    echo [ERROR] EDK2 environment not set up!
    echo [INFO] Run 'edksetup.bat' first.
    exit /b 1
)

REM Set build parameters
set ARCH=X64
set TARGET=RELEASE
set TOOLCHAIN=VS2019

echo [*] Building EfiMemoryDriver...
echo     Architecture: %ARCH%
echo     Target: %TARGET%
echo     Toolchain: %TOOLCHAIN%
echo.

REM Build Loader
echo [*] Building Loader...
call build -a %ARCH% -t %TOOLCHAIN% -p EfiMemoryDriver/EfiMemoryDriver.dsc -m Loader/Loader.inf -b %TARGET%
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Loader build failed!
    exit /b %ERRORLEVEL%
)

REM Build Driver
echo [*] Building EfiMemoryDriver...
call build -a %ARCH% -t %TOOLCHAIN% -p EfiMemoryDriver/EfiMemoryDriver.dsc -m EfiMemoryDriver/EfiMemoryDriver.inf -b %TARGET%
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Driver build failed!
    exit /b %ERRORLEVEL%
)

echo.
echo ========================================
echo   Build Successful!
echo ========================================
echo.
echo Output files:
echo   Build\EfiMemoryDriver\%TARGET%_%TOOLCHAIN%\%ARCH%\Loader.efi
echo   Build\EfiMemoryDriver\%TARGET%_%TOOLCHAIN%\%ARCH%\EfiMemoryDriver.efi
echo.
echo Next steps:
echo   1. Disable Secure Boot in BIOS
echo   2. Backup original bootmgfw.efi:
echo      mountvol S: /s
echo      copy S:\EFI\Microsoft\Boot\bootmgfw.efi S:\EFI\Microsoft\Boot\bootmgfw_orig.efi
echo   3. Copy our files:
echo      copy Loader.efi S:\EFI\Microsoft\Boot\bootmgfw.efi
echo      copy EfiMemoryDriver.efi S:\EFI\Microsoft\Boot\EfiMemoryDriver.efi
echo   4. Reboot and run test application
echo.
