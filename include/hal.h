/* Everything the interface needs from the machine. os/hw.c implements it for
 * the PC; tests/host.c implements it for testing on a normal computer. */
#pragma once
#include <stdint.h>

#define SCREEN_W 80
#define SCREEN_H 25

enum { KEY_NONE = 0, KEY_ESC = 27, KEY_UP = 256, KEY_DOWN, KEY_LEFT, KEY_RIGHT };

struct clock { int hour, min, sec, day, month, year; };

void hal_present(const uint16_t *cells, int cursor_x, int cursor_y); /* -1: hide */
int hal_key(void);                      /* KEY_NONE if nothing is waiting */
void hal_sleep_ms(unsigned ms);
void hal_clock(struct clock *c);
uint32_t hal_memory_mib(void);
void hal_cpu_vendor(char out[13]);
void hal_reboot(void);
void hal_poweroff(void);
