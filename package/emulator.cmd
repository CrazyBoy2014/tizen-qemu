@echo on
setlocal enabledelayedexpansion
REM Windows command script for emulator launcher

REM Set script directory and emulator paths
set SCRIPT_DIR=%~dp0
set EMULATOR_BIN_PATH=%SCRIPT_DIR%

REM Set SDL environment variables for Windows
set SDL_STDIO_REDIRECT=0

REM Add bin directory and mingw64/bin to PATH for DLL loading
set PATH=%EMULATOR_BIN_PATH%\mingw64\bin;%EMULATOR_BIN_PATH%;%PATH%

REM Set platform independent environment variables
REM for VIGS
set VIGS_SYNC_READ_PIXELS=1

REM Set working directory to bin directory for relative path resolution
cd /d "%EMULATOR_BIN_PATH%"

REM Initialize variables
set WITH_GDB=no
set CONFIG_FILE=
set QEMU_ARGS=
set QEMU_LOG_FILE=%TEMP%\qemu_debug_%RANDOM%_%TIME:~0,2%%TIME:~3,2%%TIME:~6,2%.log

REM Check --with-gdb option
if "%1"=="--with-gdb" (
    set WITH_GDB=yes
    shift
)

REM Check --conf option
if "%1"=="--conf" (
    if "%2"=="" (
        echo ERROR: --conf option requires a configuration file argument
        exit /b 1
    )
    
    set CONFIG_FILE=%2
    shift
    shift
    
    REM Verify CONFIG_FILE is set
    if "!CONFIG_FILE!"=="" (
        echo ERROR: Configuration file path is empty
        exit /b 1
    )
    
    echo [DEBUG] ConfigFile: !CONFIG_FILE!
    echo [DEBUG] Checking if config file exists...
    if not exist "!CONFIG_FILE!" (
        echo ERROR: Configuration file not found: !CONFIG_FILE!
        exit /b 1
    )
    echo [DEBUG] Config file found
    
    REM QEMU now handles --conf directly, no need to parse with PowerShell
    REM Just pass the --conf option to QEMU
    set QEMU_ARGS=--conf "!CONFIG_FILE!"
)

REM Try to use default conf file if no options provided
if "%1"=="" (
    if exist "%USERPROFILE%\.emulator_default.conf" (
        set CONFIG_FILE=%USERPROFILE%\.emulator_default.conf
        echo No options provided. Use default conf file [%USERPROFILE%\.emulator_default.conf].
        
        REM QEMU now handles --conf directly, no need to parse with PowerShell
        REM Just pass the --conf option to QEMU
        set QEMU_ARGS=--conf "!CONFIG_FILE!"
    )
)

REM Run emulator
if "%WITH_GDB%"=="yes" (
    echo Would run with gdb: "%EMULATOR_BIN_PATH%\emulator-x86_64.exe" %QEMU_ARGS%
) else (
    echo [INFO] Running emulator...
    echo [INFO] Executable: "%EMULATOR_BIN_PATH%\emulator-x86_64.exe"
    echo [INFO] QEMU Args: !QEMU_ARGS!
    echo [INFO] Full command: "%EMULATOR_BIN_PATH%\emulator-x86_64.exe" !QEMU_ARGS!
    echo [INFO] Debug log: !QEMU_LOG_FILE!
    echo.
    
    REM Run emulator with debug options and redirect output to log file
    REM Add comprehensive debug traces for graphics, display, and all QEMU warnings/errors
    REM WHPX accelerator traces
    REM Graphics/Display traces
    REM Virtio GPU traces
    REM Accelerator traces
    REM CPU/Machine initialization traces
    REM Memory traces
    "%EMULATOR_BIN_PATH%\emulator-x86_64.exe" %QEMU_ARGS% --qemu -d trace:whpx* -d trace:vga* -d trace:virgl* -d trace:ui* -d trace:display* -d trace:graphics* -d trace:virtio-gpu* -d trace:accel* -d trace:cpus* -d trace:machine* -d trace:memory* -d trace:pci* -d int -d unimp -d guest_errors > "!QEMU_LOG_FILE!" 2>&1
    set EMULATOR_EXITCODE=!errorlevel!
    
    echo.
    echo [INFO] Emulator exited with code: !EMULATOR_EXITCODE!
    echo.
    
    REM Display debug log file contents
    echo =====================================================
    echo QEMU Debug Log:
    echo =====================================================
    if exist "!QEMU_LOG_FILE!" (
        type "!QEMU_LOG_FILE!"
    ) else (
        echo No debug log file found.
    )
    echo =====================================================
    echo.
)
