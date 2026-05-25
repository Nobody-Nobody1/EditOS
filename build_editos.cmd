@echo off
setlocal enabledelayedexpansion

echo Creating build directory...
if not exist build mkdir build

echo Assembling bootloader...
nasm -f bin boot.asm -o build/boot.bin

echo Compiling all C files in src...
set OBJFILES=
for %%f in (src\*.c) do (
    echo Compiling %%f...
    i686-elf-gcc -ffreestanding -m32 -I include -c %%f -o build\%%~nf.o
    set OBJFILES=!OBJFILES! build\%%~nf.o
)

echo Linking kernel...
i686-elf-ld -m elf_i386 -T linker.ld -o build/kernel.elf !OBJFILES!

echo Converting to flat binary...
i686-elf-objcopy -O binary build/kernel.elf build/kernel.bin

echo Creating disk image...
copy /b build\boot.bin + build\kernel.bin build\editos.img

echo Running QEMU...
qemu-system-i386 -drive file=build/editos.img,format=raw,if=floppy

pause