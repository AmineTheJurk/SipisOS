/* Snake */
#include "tui.h"

#define W    60
#define H    18
#define OX   10
#define OY   4
#define MAXL (W * H)

static uint32_t seed;

static uint32_t rnd(uint32_t n)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed % n;
}

static int sx[MAXL], sy[MAXL];

static int occupied(int x, int y, int len)
{
    for (int i = 0; i < len; i++)
        if (sx[i] == x && sy[i] == y)
            return 1;
    return 0;
}

static void place_food(int *fx, int *fy, int len)
{
    do {
        *fx = rnd(W);
        *fy = rnd(H);
    } while (occupied(*fx, *fy, len));
}

/* One game; returns 1 to play again */
static int play(void)
{
    struct clock c;
    hal_clock(&c);
    seed ^= c.sec + c.min * 60 + c.hour * 3600 + 0x9E3779B9u;
    if (!seed)
        seed = 1;

    int len = 4, dx = 1, dy = 0, score = 0, fx, fy;
    for (int i = 0; i < len; i++) {
        sx[i] = W / 2 - i;
        sy[i] = H / 2;
    }
    place_food(&fx, &fy, len);

    for (;;) {
        char num[12];
        tui_frame("Arrows: steer   Esc: back");
        tui_window(OX - 1, OY - 1, W + 2, H + 2, "Snake");
        tui_fill(OX, OY, W, H, ' ', COL(WHITE, BLACK));
        for (int i = 0; i < len; i++)
            tui_put(OX + sx[i], OY + sy[i], i ? '\xB1' : '\xDB', COL(LGREEN, BLACK));
        tui_put(OX + fx, OY + fy, '\x04', COL(LRED, BLACK));
        tui_text(10, 2, "Score:", C_BAR);
        tui_number(num, score);
        tui_text(17, 2, num, C_BAR);
        tui_show(-1, -1);

        /* Take one turn per step, so the snake cannot reverse into itself */
        hal_sleep_ms(120);
        int k, turned = 0;
        while ((k = hal_key()) != KEY_NONE) {
            if (k == KEY_ESC)
                return 0;
            if (turned)
                continue;
            if (k == KEY_UP && !dy) { dx = 0; dy = -1; turned = 1; }
            else if (k == KEY_DOWN && !dy) { dx = 0; dy = 1; turned = 1; }
            else if (k == KEY_LEFT && !dx) { dx = -1; dy = 0; turned = 1; }
            else if (k == KEY_RIGHT && !dx) { dx = 1; dy = 0; turned = 1; }
        }

        int nx = sx[0] + dx, ny = sy[0] + dy;
        int eat = nx == fx && ny == fy;
        /* The tail moves away this step unless the snake is growing */
        if (nx < 0 || nx >= W || ny < 0 || ny >= H ||
            occupied(nx, ny, eat ? len : len - 1))
            break;
        if (eat && len < MAXL - 1) {
            len++;
            score += 10;
        }
        for (int i = len - 1; i > 0; i--) {
            sx[i] = sx[i - 1];
            sy[i] = sy[i - 1];
        }
        sx[0] = nx;
        sy[0] = ny;
        if (eat)
            place_food(&fx, &fy, len);
    }

    tui_window(25, 10, 30, 5, "Game over");
    tui_text(28, 12, "Enter: again   Esc: back", C_WIN);
    tui_show(-1, -1);
    for (;;) {
        int k = tui_wait_key();
        if (k == KEY_ESC)
            return 0;
        if (k == '\n')
            return 1;
    }
}

void app_snake(void)
{
    while (play())
        ;
}
