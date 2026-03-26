@echo off
REM ========================================================
REM  Install EFI Memory Driver
REM  
REM  WARNING: This script modifies boot files!
REM  Make sure you have a recovery USB ready!
REM
REM  RUN AS ADMINISTRATOR
REM ========================================================

echo ========================================
echo   EFI Memory Driver Installer
echo ========================================
echo.
echo WARNING: This will modify your boot configuration!
echo Make sure you have:
echo   - Disabled Secure Boot in BIOS
echo   - A Windows recovery USB ready
echo   - A backup of important data
echo.
pause

REM Check for admin rights
net session >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] This script requires Administrator privileges!
    echo [INFO] Right-click and select "Run as administrator"
    pause
    exit /b 1
)

REM Mount EFI partition
echo [*] Mounting EFI partition...

REM Fix for "Folder is not empty": Unmount S: if it's already mounted from a previous run
if exist S:\ (
    echo [INFO] S: is already mounted. Unmounting first...
    mountvol S: /d
)

mountvol S: /s
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to mount EFI partition
    pause
    exit /b 1
)
echo [OK] EFI partition mounted on S:

REM Check if original bootmgfw exists
if not exist "S:\EFI\Microsoft\Boot\bootmgfw.efi" (
    echo [ERROR] bootmgfw.efi not found!
    mountvol S: /d
    pause
    exit /b 1
)

REM Check if local bootmgfw.efi exists (source for original)
if not exist "bootmgfw.efi" (
    echo [ERROR] bootmgfw.efi not found in current directory!
    echo [INFO] Please place a clean Windows Boot Loader "bootmgfw.efi" here.
    mountvol S: /d
    pause
    exit /b 1
)

echo [*] Installing CLEAN original bootloader (bootmgfw_orig.efi)...
copy /Y "bootmgfw.efi" "S:\EFI\Microsoft\Boot\bootmgfw_orig.efi"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to install original bootloader!
    mountvol S: /d
    pause
    exit /b 1
)
echo [OK] Original bootloader installed

REM Check if our binaries exist
if not exist "Loader.efi" (
    echo [ERROR] Loader.efi not found in current directory!
    echo [INFO] Build the project first and copy files here.
    mountvol S: /d
    pause
    exit /b 1
)
if not exist "EfiMemoryDriver.efi" (
    echo [ERROR] EfiMemoryDriver.efi not found in current directory!
    mountvol S: /d
    pause
    exit /b 1
)

REM Install Driver (Payload)
echo [*] Installing EfiMemoryDriver.efi...
copy /Y "EfiMemoryDriver.efi" "S:\EFI\Microsoft\Boot\EfiMemoryDriver.efi"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to install EfiMemoryDriver.efi!
    mountvol S: /d
    pause
    exit /b 1
)

REM Install Loader (Bootmgfw replacement)
echo [*] Installing Loader (bootmgfw.efi)...
copy /Y "Loader.efi" "S:\EFI\Microsoft\Boot\bootmgfw.efi"
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to install Loader!
    mountvol S: /d
    pause
    exit /b 1
)

echo [OK] Installation complete!

REM Unmount
mountvol S: /d

echo.
echo ========================================
echo   Installation Successful!
echo ========================================
echo.
echo Next steps:
echo   1. Reboot your computer
echo   2. You should see "EFI Memory Driver" message during boot
echo   3. Run test_efi.exe as Administrator to verify
echo.
echo To uninstall:
echo   - Run uninstall_efi.bat
echo   - Or manually restore bootmgfw_orig.efi from recovery
echo.
pause
