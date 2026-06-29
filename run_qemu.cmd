@echo off
setlocal

REM Find qemu-system-x86_64.exe in Windows PATH
for %%X in (qemu-system-x86_64.exe) do (
    if not "%%~$PATH:X"=="" (
        set QEMU=%%~$PATH:X
    )
)

if "%QEMU%"=="" (
    echo ERROR: qemu-system-x86_64.exe not found in PATH.
    echo Add QEMU to your PATH or edit this script.
    exit /b 1
)

echo Using QEMU at: %QEMU%

REM Run QEMU with VGA
"%QEMU%" ^
    -m 512M ^
    -drive file=%1,format=raw ^
    -vga std ^
    -display sdl

endlocal