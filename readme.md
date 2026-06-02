# EditOS
- needs updating due to full file wipe and reset of progress
## OS info
- It implements it's own filesystem so it's possible to create, edit and delete files without file permissions
- Intentionally built to have no permission set since the User should own it fully

## Debugging files, could be used for automation
- Run build_editos.cmd to run the build script
- build_disk.py creates the disk.img file by adding the boot.bin file and kernel.bin with sectors for files to exist
- Run scan_project.py to find any repeat c code
- Run addfile.py with a file argument to add a file to the filesystem manually, may get removed later when it's possible to delete and create files directly in the os
- Run calc_sectors.py when you want to know how many sectors kernel.bin takes up

## Important Info
- calc_sectors.py doesn't automatically change boot.asm to the correct amount of sectors, change the variable in boot.asm named kernel_sectors to the desired amount of sectors to allocate for the kernel

### Requirements in path
- nasm
- i686-elf-tools-windows
- qemu

## Important Files
- Boot.asm is the assembly bootloader file
- Kernel.c is the main file that calls functions as the entry point
- Screen.c has functions for the screen
- Keyboard.c has functions for the keyboard
- Filesystem.c has functions for the filesystem
- Disk.c has functions for the disk
- String.c has functions to replace the standard String.c file which isnt available due to the fact that it's being built for bare-metal hardware
- Terminal.c has the functions to use a terminal interface, it handles both I/O and the command execution

## Future Ideas for Implementation
- creating files
- deleting files
- automated GitHub releases
- automated iso file creation
- more commands like windows or Linux
- editing files if that's not possible currently
- Possibly making a programming language to use
- Possibly making a specific file extension
- Adding a deletefile.py to delete files that add file.py adds
- Creating a tool to make it possible to view the filesystem by uploading the disk.img itself