@echo off
echo Building all ASM files...

if not exist bin mkdir bin

for %%f in (*.asm) do (
    echo Assembling %%f...
    nasm -f bin "%%f" -o "bin\%%~nf.bin"
)

echo.
echo Creating floppy image...

if exist os.img del os.img
fsutil file createnew os.img 1474560 >nul

echo Writing bootloader to sector 0...
copy /b bin\boot.bin os.img >nul

echo Writing kernel to sector 1...

powershell -command ^
  "$img = [IO.File]::Open('os.img','Open','ReadWrite');" ^
  "$img.Seek(512,0) | Out-Null;" ^
  "$k = [IO.File]::ReadAllBytes('bin/kernel.bin');" ^
  "$img.Write($k,0,$k.Length);" ^
  "$img.Close()"

echo.
echo Running QEMU...

qemu-system-i386 -fda os.img