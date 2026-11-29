/* Text-mode drawing into an off-screen buffer */
#include "tui.h"

static uint16_t cells[SCREEN_W * SCREEN_H];
static int last_second = -1;
static int cur_x = -1, cur_y = -1;

void tui_put(int x, int y, char c, uint8_t col)
{
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H)
        cells[y * SCREEN_W + x] = (uint8_t)c | (col << 8);
}

void tui_text(int x, int y, const char *s, uint8_t col)
{
    while (*s)
        tui_put(x++, y, *s++, col);
}

void tui_fill(int x, int y, int w, int h, char c, uint8_t col)
{
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            tui_put(i, j, c, col);
}

unsigned tui_strlen(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}

void tui_window(int x, int y, int w, int h, const char *title)
{
    tui_fill(x, y, w, h, ' ', C_WIN);
    for (int i = 1; i < w - 1; i++) {                   /* double lines */
        tui_put(x + i, y, '\xCD', C_WIN);
        tui_put(x + i, y + h - 1, '\xCD', C_WIN);
    }
    for (int j = 1; j < h - 1; j++) {
        tui_put(x, y + j, '\xBA', C_WIN);
        tui_put(x + w - 1, y + j, '\xBA', C_WIN);
    }
    tui_put(x, y, '\xC9', C_WIN);
    tui_put(x + w - 1, y, '\xBB', C_WIN);
    tui_put(x, y + h - 1, '\xC8', C_WIN);
    tui_put(x + w - 1, y + h - 1, '\xBC', C_WIN);
    int tx = x + (w - (int)tui_strlen(title) - 2) / 2;
    tui_put(tx, y, ' ', C_WIN);
    tui_text(tx + 1, y, title, C_WIN);
    tui_put(tx + 1 + tui_strlen(title), y, ' ', C_WIN);
}

static void two_digits(char *out, int v)
{
    out[0] = '0' + (v / 10) % 10;
    out[1] = '0' + v % 10;
}

void tui_clockbar(void)
{
    struct clock c;
    char t[9] = "00:00:00";
    hal_clock(&c);
    two_digits(t, c.hour);
    two_digits(t + 3, c.min);
    two_digits(t + 6, c.sec);
    tui_text(SCREEN_W - 9, 0, t, C_BAR);
    last_second = c.sec;
}

void tui_frame(const char *help)
{
    tui_fill(0, 1, SCREEN_W, SCREEN_H - 2, '\xB0', C_DESK);
    tui_fill(0, 0, SCREEN_W, 1, ' ', C_BAR);
    tui_text(1, 0, "SipisOS", C_BAR);
    tui_fill(0, SCREEN_H - 1, SCREEN_W, 1, ' ', C_BAR);
    tui_text(1, SCREEN_H - 1, help, C_BAR);
    tui_clockbar();
}

void tui_show(int x, int y)
{
    cur_x = x;
    cur_y = y;
    hal_present(cells, x, y);
}

int tui_wait_key(void)
{
    for (;;) {
        int k = hal_key();
        if (k != KEY_NONE)
            return k;
        struct clock c;
        hal_clock(&c);
        if (c.sec != last_second) {
            tui_clockbar();
            hal_present(cells, cur_x, cur_y);
        }
        hal_sleep_ms(10);
    }
}

void tui_number(char *out, int32_t v)
{
    char tmp[12];
    int n = 0, i = 0;
    uint32_t u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
    do {
        tmp[n++] = '0' + u % 10;
        u /= 10;
    } while (u);
    if (v < 0)
        out[i++] = '-';
    while (n)
        out[i++] = tmp[--n];
    out[i] = '\0';
}
