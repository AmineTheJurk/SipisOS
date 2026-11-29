# SipisOS

A small 32-bit x86 operating system with a text-mode interface, built on
[SipisKernel](https://github.com/AmineTheJurk/SipisKernel).

Releated (Or Used) Projects :
[SipisKernel](https://github.com/AmineTheJurk/SipisKernel)


- **Interface:** menu with a clock, files and editor (kept in memory, lost on
  reboot), calculator, Snake, system info, reboot and shut down
- **From SipisKernel:** serial, VGA text and framebuffer output, interrupts,
  timer, keyboard, ELF modules and Ethernet drivers

## Build and run

Linux / WSL needs `make`, `bash`, `gcc` with `-m32` support, binutils and QEMU.
Windows: open the **MSYS2 UCRT64** terminal and install:

    pacman -S --needed git make mingw-w64-ucrt-x86_64-clang mingw-w64-ucrt-x86_64-lld mingw-w64-ucrt-x86_64-qemu

Then:

    make newconfig      # S saves, E exits
    make compilenow     # output: arch/x86-32/sipisos.elf
    make run

`make oldconfigfile` reuses the saved `.configcompile`. Turn off **TUI** to get
the plain kernel. At boot, press Enter to leave the boot log and start SipisOS.
`make run NIC=<model>` picks the emulated network card.

`make test` (Linux) checks the interface with scripted key presses.

## Limits

BIOS boot only. US keyboard layout. Shut down works in virtual machines only.
Not tested on real hardware. The Ethernet drivers are small rewrites based on
OpenBSD's; each file keeps its original licence notice, and some include the old
BSD advertising clause.

