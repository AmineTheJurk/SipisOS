/* Connects the interface to SipisKernel's drivers */
#include "drivers.h"
#include "hal.h"
#include "io.h"
#include "kernel.h"

static uint32_t memory_mib;

void hal_set_memory(uint32_t mib) { memory_mib = mib; }
uint32_t hal_memory_mib(void) { return memory_mib; }

#ifdef CONFIG_FRAMEBUFFER
/* The 16 text-mode colours */
static const uint32_t palette[16] = {
    0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
    0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF
};

static uint32_t cw, ch, gw, scale, ox, oy;

/* The framebuffer font only has ASCII, so draw the other characters */
static void draw_cell(int col, int row, uint16_t cell, int cursor)
{
    uint8_t c = cell & 0xFF;
    uint32_t fg = palette[(cell >> 8) & 15], bg = palette[(cell >> 12) & 15];
    uint32_t x = ox + col * cw, y = oy + row * ch;
    uint32_t mx = cw / 2 - 1, my = ch / 2 - 1;      /* centre of the cell */

    fb_fill_rect(x, y, cw, ch, bg);
    if (c >= 32 && c < 127) {
        const uint8_t *glyph = font5x7[c - 32];
        uint32_t gy0 = (ch - 8 * scale) / 2, x0 = x + (cw - gw) / 2;
        for (uint32_t px = 0; px < gw; px++)        /* stretch 5 columns */
            for (int gy = 0; gy < 8; gy++)
                if (glyph[px * 5 / gw] & (1 << gy))
                    fb_fill_rect(x0 + px, y + gy0 + gy * scale, 1, scale, fg);
    } else if (c == 0xDB) {                         /* solid block */
        fb_fill_rect(x, y, cw, ch, fg);
    } else if (c == 0xB0 || c == 0xB1) {            /* shades */
        uint32_t step = c == 0xB0 ? 4 : 2;
        for (uint32_t j = 0; j < ch; j += 2)
            for (uint32_t i = (j / 2) % 2 * (step / 2); i < cw; i += step)
                fb_fill_rect(x + i, y + j, 1, 1, fg);
    } else if (c == 0x04) {                         /* diamond */
        for (uint32_t i = 0; i <= mx; i++)
            fb_fill_rect(x + mx - i, y + my - (mx - i), 2 * i + 1,
                         2 * (mx - i) + 1, fg);
    } else {
        int left = c == 0xCD || c == 0xBB || c == 0xBC;
        int right = c == 0xCD || c == 0xC9 || c == 0xC8;
        int up = c == 0xBA || c == 0xC8 || c == 0xBC;
        int down = c == 0xBA || c == 0xC9 || c == 0xBB;
        if (left)  fb_fill_rect(x, y + my, mx + 2, 2, fg);
        if (right) fb_fill_rect(x + mx, y + my, cw - mx, 2, fg);
        if (up)    fb_fill_rect(x + mx, y, 2, my + 2, fg);
        if (down)  fb_fill_rect(x + mx, y + my, 2, ch - my, fg);
    }
    if (cursor)
        fb_fill_rect(x, y + ch - 3, cw, 3, fg);
}

/* Only changed cells are redrawn: filling the whole screen is slow */
static void present_fb(const uint16_t *cells, int cx, int cy)
{
    static uint16_t shown[SCREEN_W * SCREEN_H];
    static int ready, old_cursor = -1;
    int cursor = cx < 0 ? -1 : cy * SCREEN_W + cx;

    if (!ready) {
        uint32_t w, h;
        fb_size(&w, &h);
        cw = w / SCREEN_W;
        ch = h / SCREEN_H;
        if (ch > 2 * cw)
            ch = 2 * cw;
        gw = cw * 4 / 5;                /* leave a gap between letters */
        scale = ch / 9;
        if (!scale)
            scale = 1;
        ox = (w - cw * SCREEN_W) / 2;
        oy = (h - ch * SCREEN_H) / 2;
        fb_fill_rect(0, 0, w, h, 0);
    }
    for (int i = 0; i < SCREEN_W * SCREEN_H; i++)
        if (!ready || cells[i] != shown[i] ||
            (cursor != old_cursor && (i == cursor || i == old_cursor))) {
            draw_cell(i % SCREEN_W, i / SCREEN_W, cells[i], i == cursor);
            shown[i] = cells[i];
        }
    ready = 1;
    old_cursor = cursor;
}
#endif

void hal_present(const uint16_t *cells, int cx, int cy)
{
    (void)cells; (void)cx; (void)cy;
#ifdef CONFIG_FRAMEBUFFER
    if (fb_active()) {
        present_fb(cells, cx, cy);
        return;
    }
#endif
#ifdef CONFIG_VGA_TEXT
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
#endif
}

int hal_key(void)
{
    return keyboard_getchar();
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
