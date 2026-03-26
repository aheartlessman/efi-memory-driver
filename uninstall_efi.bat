@echo off
REM ========================================================
REM  Uninstall EFI Memory Driver
REM  
REM  Restores original Windows bootloader
REM
REM  RUN AS ADMINISTRATOR
REM ========================================================

echo ========================================
echo   EFI Memory Driver Uninstaller
echo ========================================
echo.

REM Check for admin rights
net session >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] This script requires Administrator privileges!
    pause
    exit /b 1
)

REM Mount EFI partition
echo [*] Mounting EFI partition...
mountvol S: /s
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to mount EFI partition
    pause
    exit /b 1
)

REM Check if backup exists
if not exist "S:\EFI\Microsoft\Boot\bootmgfw_orig.efi" (
    echo [ERROR] Backup file bootmgfw_orig.efi not found!
    echo [INFO] You may need to use Windows Recovery to restore boot files.
    mountvol S: /d
    pause
    exit /b 1
)

REM Restore original bootmgfw
echo [*] Restoring original bootmgfw.efi...
copy /Y "S:\EFI\Microsoft\Boot\bootmgfw_orig.efi" "S:\EFI\Microsoft\Boot\bootmgfw.efi"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to restore!
    mountvol S: /d
    pause
    exit /b 1
)

echo [OK] Original bootloader restored!

REM Unmount
mountvol S: /d

echo.
echo ========================================
echo   Uninstall Complete!
echo ========================================
echo.
echo Reboot your computer to use original Windows bootloader.
echo.
pause
