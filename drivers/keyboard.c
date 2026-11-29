/* PS/2 keyboard, scancode set 1, US layout */
#include "drivers.h"
#include "hal.h"
#include "interrupts.h"
#include "io.h"

static const char normal[58] =
    "\0\0331234567890-=\b\tqwertyuiop[]\n\0asdfghjkl;'`\0\\zxcvbnm,./\0*\0 ";
static const char shifted[58] =
    "\0\033!@#$%^&*()_+\b\tQWERTYUIOP{}\n\0ASDFGHJKL:\"~\0|ZXCVBNM<>?\0*\0 ";

static volatile uint16_t buf[64];
static volatile uint32_t head, tail;
static int shift, extended;

static void on_key(void)
{
    uint8_t sc = inb(0x60);

    if (sc == 0xE0) {
        extended = 1;
        return;
    }
    int ext = extended;
    extended = 0;
    if (ext && ((sc & 0x7F) == 0x2A || (sc & 0x7F) == 0x36))
        return;                 /* fake shift sent with some keys */

    if (sc == 0x2A || sc == 0x36) {
        shift = 1;
        return;
    }
    if (sc == 0xAA || sc == 0xB6) {
        shift = 0;
        return;
    }
    uint16_t c;
    if (sc == 0x48)
        c = KEY_UP;
    else if (sc == 0x50)
        c = KEY_DOWN;
    else if (sc == 0x4B)
        c = KEY_LEFT;
    else if (sc == 0x4D)
        c = KEY_RIGHT;
    else if (sc < sizeof(normal))
        c = (uint8_t)(shift ? shifted[sc] : normal[sc]);
    else
        return;                 /* key releases and unmapped keys */

    if (c && c != '\t' && head - tail < 64) {
        buf[head % 64] = c;
        head++;
    }
}

int keyboard_getchar(void)
{
    if (head == tail)
        return 0;
    int c = buf[tail % 64];
    tail++;
    return c;
}

void keyboard_init(void)
{
    while (inb(0x64) & 1)       /* drop stale bytes */
        inb(0x60);
    irq_install(1, on_key);
}
