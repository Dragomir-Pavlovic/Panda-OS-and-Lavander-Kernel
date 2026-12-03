# Panda OS

A simple 32-bit x86 operating system and kernel written in C and Assembly.

## Prerequisites

To build and run Panda OS on a Debian/Ubuntu-based Linux system, you need the following tools installed:
* `gcc` (with 32-bit multilib support: `gcc-multilib`)
* `binutils` (`as` and `ld`)
* `grub-pc-bin` and `xorriso` (for `grub-mkrescue`)
* `qemu-system-x86` (for `qemu-system-i386`)

You can install all dependencies on Ubuntu/Debian with:
```bash
sudo apt update
sudo apt install build-essential gcc-multilib grub-pc-bin xorriso qemu-system-x86
```

## Building and Running

## Building and Running

1. Clone the repository:
   ```bash
   git clone https://github.com
   cd Panda-OS-and-Lavander-Kernel
   ```

2. Make the build script executable and run it:
   ```bash
   chmod +x build.sh
   ./build.sh
   ```

This will compile the bootloader and kernel, generate `panda_os.iso`, and automatically launch the OS in QEMU.

## Project Structure

* `boot.s` - 32-bit assembly bootloader
* `kernel.c` - Main kernel source code
* `linker.ld` - Custom linker script
* `grub.cfg` - GRUB bootloader configuration
* `build.sh` - Build and run automation script

