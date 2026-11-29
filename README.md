# SipisOS

A small 32-bit x86 operating system with a text-mode interface.

- Main menu with a clock
- Files and a text editor (kept in memory: they vanish on reboot)
- Integer calculator
- Snake
- System info, reboot, shut down

## Build and run

Linux / WSL needs `make`, `gcc` with `-m32` support, binutils and QEMU.

Windows: open the **MSYS2 UCRT64** terminal and install:

    pacman -S --needed git make mingw-w64-ucrt-x86_64-clang mingw-w64-ucrt-x86_64-lld mingw-w64-ucrt-x86_64-qemu

Then:

    make
    make run

`make test` (Linux) checks the interface with scripted key presses.

## Limits

BIOS boot only. US keyboard layout. Needs VGA text mode. Shut down works in
virtual machines only. Not tested on real hardware.
