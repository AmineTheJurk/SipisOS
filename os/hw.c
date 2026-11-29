/* PC hardware, all polled: no interrupts are used */
#include "hal.h"

static inline void outb(uint16_t p, uint8_t v) { __asm__ volatile("outb %0, %1" : : "a"(v), "Nd"(p)); }
static inline void outw(uint16_t p, uint16_t v) { __asm__ volatile("outw %0, %1" : : "a"(v), "Nd"(p)); }
static inline uint8_t inb(uint16_t p) { uint8_t v; __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(p)); return v; }

static uint32_t memory_mib;

void hw_set_memory(uint32_t mib) { memory_mib = mib; }
uint32_t hal_memory_mib(void) { return memory_mib; }

void hal_present(const uint16_t *cells, int cx, int cy)
{
    volatile uint16_t *vga = (volatile uint16_t *)0xB8000;
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++)
        vga[i] = cells[i];

    if (cx < 0) {
        outb(0x3D4, 0x0A); outb(0x3D5, 0x20);           /* hide cursor */
        return;
    }
    outb(0x3D4, 0x0A); outb(0x3D5, 14);
    outb(0x3D4, 0x0B); outb(0x3D5, 15);
    uint16_t pos = cy * SCREEN_W + cx;
    outb(0x3D4, 14); outb(0x3D5, pos >> 8);
    outb(0x3D4, 15); outb(0x3D5, pos & 0xFF);
}

/* PS/2 scancode set 1, US layout */
static const char normal[58] =
    "\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
static const char shifted[58] =
    "\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";

int hal_key(void)
{
    static int shift, extended;

    while (inb(0x64) & 1) {
        uint8_t status = inb(0x64);
        uint8_t sc = inb(0x60);
        if (status & 0x20)                              /* mouse byte */
            continue;
        if (sc == 0xE0) {
            extended = 1;
            continue;
        }
        int ext = extended;
        extended = 0;
        if ((sc & 0x7F) == 0x2A || (sc & 0x7F) == 0x36) {
            if (!ext)
                shift = !(sc & 0x80);
            continue;
        }
        if (sc & 0x80)                                  /* key released */
            continue;
        if (sc == 0x48) return KEY_UP;
        if (sc == 0x50) return KEY_DOWN;
        if (sc == 0x4B) return KEY_LEFT;
        if (sc == 0x4D) return KEY_RIGHT;
        if (sc < sizeof(normal)) {
            char c = shift ? shifted[sc] : normal[sc];
            if (c)
                return c;
        }
    }
    return KEY_NONE;
}

/* PIT channel 2 as a one-shot, about 1 ms per round */
void hal_sleep_ms(unsigned ms)
{
    while (ms--) {
        uint8_t gate = (inb(0x61) & ~0x02) | 0x01;
        outb(0x61, gate & ~0x01);
        outb(0x43, 0xB0);
        outb(0x42, 1193 & 0xFF);
        outb(0x42, 1193 >> 8);
        outb(0x61, gate);
        for (uint32_t i = 0; i < 1000000 && !(inb(0x61) & 0x20); i++)
            ;
    }
}

static uint8_t cmos(uint8_t reg)
{
    outb(0x70, reg);
    return inb(0x71);
}

void hal_clock(struct clock *c)
{
    for (int i = 0; i < 100000 && (cmos(0x0A) & 0x80); i++)
        ;                                               /* update running */
    uint8_t mode = cmos(0x0B);
    int v[6] = { cmos(4), cmos(2), cmos(0), cmos(7), cmos(8), cmos(9) };
    int pm = v[0] & 0x80;
    v[0] &= 0x7F;
    if (!(mode & 0x04))                                 /* BCD */
        for (int i = 0; i < 6; i++)
            v[i] = (v[i] & 0x0F) + (v[i] >> 4) * 10;
    if (!(mode & 0x02))                                 /* 12-hour clock */
        v[0] = v[0] % 12 + (pm ? 12 : 0);
    c->hour = v[0]; c->min = v[1]; c->sec = v[2];
    c->day = v[3]; c->month = v[4]; c->year = 2000 + v[5];
}

void hal_cpu_vendor(char out[13])
{
    uint32_t a = 0, b, c, d;
    __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(d));
    uint32_t reg[3] = { b, d, c };
    for (int i = 0; i < 12; i++)
        out[i] = reg[i / 4] >> (8 * (i % 4));
    out[12] = '\0';
}

void hal_reboot(void)
{
    for (int i = 0; i < 100000 && (inb(0x64) & 2); i++)
        ;
    outb(0x64, 0xFE);                   /* pulse the CPU reset line */
}

void hal_poweroff(void)
{
    outw(0x604, 0x2000);                /* QEMU */
    outw(0xB004, 0x2000);               /* Bochs, old QEMU */
    outw(0x4004, 0x3400);               /* VirtualBox */
}
