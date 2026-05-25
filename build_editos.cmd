@echo off
echo Assembling bootloader...
nasm -f bin boot.asm -o boot.bin

echo Compiling kernel...
i686-elf-gcc -ffreestanding -m32 -c kernel.c -o kernel.o

echo Linking kernel...
i686-elf-ld -m elf_i386 -T linker.ld -o kernel.bin kernel.o

echo Creating disk image...
copy /b boot.bin + kernel.bin editos.img > NUL

echo Running QEMU...
qemu-system-i386 -drive format=raw,file=editos.img

pause