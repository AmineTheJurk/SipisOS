#pragma once
#include <stddef.h>
#include "hal.h"

/* VGA colour attribute: background in the high nibble */
#define COL(fg, bg) ((uint8_t)(((bg) << 4) | (fg)))
enum { BLACK, BLUE, GREEN, CYAN, RED, MAGENTA, BROWN, LGREY,
       DGREY, LBLUE, LGREEN, LCYAN, LRED, LMAGENTA, YELLOW, WHITE };

#define C_DESK  COL(LCYAN, BLUE)
#define C_WIN   COL(BLACK, LGREY)
#define C_SEL   COL(WHITE, BLUE)
#define C_BAR   COL(BLACK, CYAN)

void tui_put(int x, int y, char c, uint8_t col);
void tui_text(int x, int y, const char *s, uint8_t col);
void tui_fill(int x, int y, int w, int h, char c, uint8_t col);
void tui_window(int x, int y, int w, int h, const char *title);
void tui_frame(const char *help);       /* desktop, title bar, help bar */
void tui_clockbar(void);
void tui_show(int cursor_x, int cursor_y);
int tui_wait_key(void);                 /* keeps the clock running */
void tui_number(char *out, int32_t v);
unsigned tui_strlen(const char *s);

void app_files(void);
void app_calc(void);
void app_snake(void);
void app_sysinfo(void);
void os_run(void);

/* Calculator core: returns NULL on success, else an error message. */
const char *calc_eval(const char *expr, int32_t *result);
