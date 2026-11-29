#include "tui.h"

void app_sysinfo(void)
{
    char cpu[13], num[12], date[11];
    struct clock c;

    hal_cpu_vendor(cpu);
    hal_clock(&c);
    date[0] = '0' + c.day / 10 % 10;
    date[1] = '0' + c.day % 10;
    date[2] = '/';
    date[3] = '0' + c.month / 10 % 10;
    date[4] = '0' + c.month % 10;
    date[5] = '/';
    tui_number(date + 6, c.year);

    tui_frame("Esc: back");
    tui_window(20, 7, 40, 10, "System info");
    tui_text(23, 9, "System:  SipisOS 0.1 (x86 32-bit)", C_WIN);
    tui_text(23, 10, "CPU:", C_WIN);
    tui_text(32, 10, cpu, C_WIN);
    tui_text(23, 11, "Memory:", C_WIN);
    tui_number(num, hal_memory_mib());
    tui_text(32, 11, num, C_WIN);
    tui_text(33 + tui_strlen(num), 11, "MiB", C_WIN);
    tui_text(23, 12, "Date:", C_WIN);
    tui_text(32, 12, date, C_WIN);
    tui_text(23, 14, "Screen:  80x25 text mode", C_WIN);
    tui_show(-1, -1);

    while (tui_wait_key() != KEY_ESC)
        ;
}
