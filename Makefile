# SipisOS
#   make        build sipisos.elf
#   make run    boot it in QEMU
#   make test   test the interface on this computer (Linux)

# The OS must be built as ELF. Linux gcc does that; use Clang and LLD elsewhere.
HOST := $(shell gcc -dumpmachine 2>/dev/null)
ifneq (,$(findstring linux,$(HOST)))
CC := gcc
LD := ld
else
CC := clang --target=i686-elf
LD := ld.lld
endif

CFLAGS := -m32 -march=i686 -std=gnu11 -O2 -Wall -Wextra -ffreestanding \
          -fno-pie -fno-pic -fno-stack-protector -fno-asynchronous-unwind-tables \
          -fcf-protection=none -mgeneral-regs-only -fno-builtin -Iinclude

UI   := os/tui.c os/menu.c apps/files.c apps/calc.c apps/snake.c apps/sysinfo.c
SRC  := boot/boot.S os/kmain.c os/hw.c $(UI)
OBJ  := $(addprefix build/,$(addsuffix .o,$(basename $(SRC))))

.PHONY: all run test clean

all: sipisos.elf

sipisos.elf: $(OBJ) boot/linker.ld
	$(LD) -m elf_i386 -nostdlib -z noexecstack -T boot/linker.ld -o $@ $(OBJ)

build/%.o: %.c include/hal.h include/tui.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

build/%.o: %.S
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: sipisos.elf
	qemu-system-i386 -kernel sipisos.elf -rtc base=localtime

test:
	@mkdir -p build
	gcc -std=gnu11 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover \
	  -Iinclude tests/host.c $(UI) -o build/test
	./build/test

clean:
	rm -rf build sipisos.elf
