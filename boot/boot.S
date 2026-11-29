/* Multiboot 1 entry point */
#define MB_MAGIC 0x1BADB002
#define MB_FLAGS 0x00000003

.section .multiboot, "a"
.align 4
.long MB_MAGIC
.long MB_FLAGS
.long -(MB_MAGIC + MB_FLAGS)

.section .bss
.align 16
stack_bottom:
    .skip 16384
stack_top:

.section .text
.global _start
_start:
    cli
    cld
    mov $stack_top, %esp
    sub $8, %esp
    push %ebx               /* multiboot info */
    push %eax               /* bootloader magic */
    call kmain
1:  hlt
    jmp 1b
