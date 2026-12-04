#!/bin/bash
set -e

# 1. Compile assembly and C code (32-bit freestanding)
as --32 boot.s -o boot.o
gcc -m32 -c kernel.c -o kernel.o -std=gnu99 -ffreestanding -O2 -Wall -Wextra
gcc -m32 -c gui.c -o gui.o -std=gnu99 -ffreestanding -O2 -Wall -Wextra
gcc -m32 -c terminal.c -o terminal.o -std=gnu99 -ffreestanding -O2 -Wall -Wextra
gcc -m32 -c snake.c -o snake.o -std=gnu99 -ffreestanding -O2 -Wall -Wextra
gcc -m32 -c calc.c -o calc.o -std=gnu99 -ffreestanding -O2 -Wall -Wextra
gcc -m32 -c psfep.c -o psfep.o -std=gnu99 -ffreestanding -O2 -Wall -Wextra

# 2. Linking into one executable kernel file
ld -m elf_i386 -T linker.ld -nostdlib boot.o kernel.o gui.o terminal.o snake.o calc.o psfep.o -o lavander.bin

# 3. Creating structure folder for GRUB ISO image
mkdir -p isodir/boot/grub
cp lavander.bin isodir/boot/lavander.bin
cp grub.cfg isodir/boot/grub/grub.cfg

# 4. Packaging in bootable panda_os.iso file
grub-mkrescue -o panda_os.iso isodir

# 5. Launching Panda OS in QEMU emulator
qemu-system-i386 -cdrom panda_os.iso

