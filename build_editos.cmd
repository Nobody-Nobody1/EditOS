@echo off
setlocal enabledelayedexpansion

echo ============================
echo   EditOS Build System
echo ============================

echo [0/6] Cleaning old build files...
del /q build\*.o 2>nul
del /q build\kernel.bin 2>nul
del /q build\kernel.elf 2>nul

echo.
echo [1/6] Creating build directory...
if not exist build mkdir build

echo.
echo [2/6] Assembling bootloader...
nasm -f bin boot.asm -o build/boot.bin -l build/boot.lst
if errorlevel 1 goto :error

echo.
echo [3/6] Compiling kernel C files...
set OBJFILES=
for %%f in (src\*.c) do (
    echo Compiling %%f...
    i686-elf-gcc -ffreestanding -m32 -O0 -I include -c %%f -o build\%%~nf.o
    if errorlevel 1 goto :error
    set OBJFILES=!OBJFILES! build\%%~nf.o
)

echo Compiling terminal modules...
for %%f in (src\terminal\*.c) do (
    echo Compiling %%f...
    i686-elf-gcc -ffreestanding -m32 -O0 -I include -c %%f -o build\%%~nf.o
    if errorlevel 1 goto :error
    set OBJFILES=!OBJFILES! build\%%~nf.o
)

echo.
echo [4/6] Linking kernel ELF...
i686-elf-ld -m elf_i386 -T linker.ld -o build/kernel.elf !OBJFILES!
if errorlevel 1 goto :error

echo.
echo [5/6] Converting kernel to flat binary...
i686-elf-objcopy -O binary build/kernel.elf build/kernel.bin
if errorlevel 1 goto :error

echo.
echo [6/6] Building disk image with filesystem...
python build_disk.py
if errorlevel 1 goto :error

echo.
echo ============================
echo   Running EditOS in QEMU
echo ============================

qemu-system-i386 -drive file=disk.img,format=raw,if=ide


goto :end

:error
echo.
echo Build failed. Check the error above.
pause
goto :end

:end
echo.