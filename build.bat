@echo off
echo Building all ASM files...

if not exist bin mkdir bin

for %%f in (*.asm) do (
    echo Assembling %%f...
    nasm -f bin "%%f" -o "bin\%%~nf.bin"
)

echo.
echo Creating floppy image...

REM Create a 1.44MB floppy
if exist os.img del os.img
fsutil file createnew os.img 1474560 >nul

echo Writing bootloader to sector 0...
copy /b bin\boot.bin os.img >nul

echo Writing kernel to sector 1...
REM Write kernel starting at byte offset 512
powershell -command ^
  "$k=[IO.File]::ReadAllBytes('bin/kernel.bin');" ^
  "[IO.File]::OpenWrite('os.img').Seek(512,0);" ^
  "[IO.File]::OpenWrite('os.img').Write($k,0,$k.Length)"

echo.
echo Running QEMU...

qemu-system-i386 -fda os.img

pause