/* Main menu */
#include "tui.h"

static const char *const items[] = {
    "Files", "Calculator", "Snake", "System info", "Reboot", "Shut down"
};
#define NITEMS 6

static void draw(int sel)
{
    tui_frame("Up/Down: move   Enter: open   1-6: shortcut");
    tui_window(26, 6, 28, NITEMS + 4, "Main menu");
    for (int i = 0; i < NITEMS; i++) {
        uint8_t col = i == sel ? C_SEL : C_WIN;
        tui_fill(28, 8 + i, 24, 1, ' ', col);
        tui_put(29, 8 + i, '1' + i, col);
        tui_text(32, 8 + i, items[i], col);
    }
    tui_show(-1, -1);
}

static void message(const char *text)
{
    tui_frame("");
    tui_window(18, 10, 44, 5, "SipisOS");
    tui_text(21, 12, text, C_WIN);
    tui_show(-1, -1);
}

void os_run(void)
{
    int sel = 0;
    for (;;) {
        draw(sel);
        int k = tui_wait_key();
        if (k == KEY_UP) {
            sel = (sel + NITEMS - 1) % NITEMS;
            continue;
        }
        if (k == KEY_DOWN) {
            sel = (sel + 1) % NITEMS;
            continue;
        }
        if (k >= '1' && k < '1' + NITEMS)
            sel = k - '1';
        else if (k != '\n')
            continue;

        switch (sel) {
        case 0: app_files(); break;
        case 1: app_calc(); break;
        case 2: app_snake(); break;
        case 3: app_sysinfo(); break;
        case 4:
            message("Rebooting...");
            hal_reboot();
            break;
        case 5:
            hal_poweroff();
            message("It is now safe to turn off your computer.");
            break;
        }
    }
}
