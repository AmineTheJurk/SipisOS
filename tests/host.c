/* Runs the interface on the host with scripted key presses and checks the
 * resulting screens. Set SHOW=1 to print them. */
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tui.h"

static uint16_t screen[SCREEN_W * SCREEN_H];
static int queue[4096], head, tail, failures, rebooted, off;
static jmp_buf done;

void hal_present(const uint16_t *c, int x, int y)
{
    (void)x; (void)y;
    memcpy(screen, c, sizeof(screen));
}
int hal_key(void) { return head < tail ? queue[head++] : KEY_NONE; }
void hal_sleep_ms(unsigned ms)
{
    static int idle;
    (void)ms;
    idle = head < tail ? 0 : idle + 1;
    if (idle > 200) {               /* script finished */
        idle = 0;
        longjmp(done, 1);
    }
}
void hal_clock(struct clock *c) { *c = (struct clock){ 16, 40, 0, 29, 11, 2026 }; }
uint32_t hal_memory_mib(void) { return 128; }
void hal_cpu_vendor(char out[13]) { strcpy(out, "TestCPU"); }
void hal_reboot(void) { rebooted = 1; }
void hal_poweroff(void) { off = 1; }

static void key(int k) { queue[tail++] = k; }
static void type(const char *s) { while (*s) key(*s++); }

/* Run the OS from the main menu until the queued keys are used up. */
static void run(void)
{
    if (!setjmp(done))
        os_run();
    head = tail = 0;
}

static void text_of(char *out)
{
    for (int y = 0; y < SCREEN_H; y++) {
        for (int x = 0; x < SCREEN_W; x++) {
            unsigned char c = screen[y * SCREEN_W + x] & 0xFF;
            *out++ = c >= 32 && c < 127 ? c : '.';
        }
        *out++ = '\n';
    }
    *out = '\0';
}

static void expect(const char *name, const char *needle)
{
    static char buf[(SCREEN_W + 1) * SCREEN_H + 1];
    text_of(buf);
    int ok = strstr(buf, needle) != NULL;
    printf("%-28s %s\n", name, ok ? "ok" : "FAILED");
    if (!ok)
        failures++;
    if (getenv("SHOW") || !ok)
        fputs(buf, stdout);
}

int main(void)
{
    int32_t v;

    run();                                      expect("main menu", "Main menu");
    key('4'); run();                            expect("system info", "128 MiB");
    key('2'); type("2+3*(4-1)\n"); run();       expect("calculator", "= 11");
    key('2'); type("1/0\n"); run();             expect("divide by zero", "division by zero");
    key('1'); run();                            expect("file list", "welcome.txt");
    key('1'); key('\n'); run();                 expect("open file", "vanish on reboot.");
    key('1'); key('n'); type("a.txt\nhello\nworld"); key(KEY_UP); type("!");
    run();                                      expect("edit with arrows", "hello!");
    key('1'); key('n'); type("b\n"); key(KEY_ESC); run();
    expect("new file listed", "a.txt");
    key('1'); key(KEY_DOWN); key('d'); key('y'); run();
    {
        char buf[(SCREEN_W + 1) * SCREEN_H + 1];
        text_of(buf);
        int gone = !strstr(buf, "a.txt");
        printf("%-28s %s\n", "delete file", gone ? "ok" : "FAILED");
        failures += !gone;
    }
    key('1'); key('n'); type("big\n");
    for (int i = 0; i < 300; i++) type("0123456789\n");
    for (int i = 0; i < 40; i++) key(KEY_UP);
    for (int i = 0; i < 50; i++) key('\b');
    run();                                      expect("long file scrolling", "0123456789");
    key('3'); run();                            expect("snake hits the wall", "Game over");
    key('5'); run();
    printf("%-28s %s\n", "reboot", rebooted ? "ok" : "FAILED");
    key('6'); run();
    printf("%-28s %s\n", "shut down", off ? "ok" : "FAILED");
    failures += !rebooted + !off;

    static const char *const bad[] = { "", "(", "2+", "2147483648", "2147483647+1",
                                       "(0-2147483647-1)/-1", "((((((((((((((((((((((((((((((((((((((((((((1" };
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
        if (!calc_eval(bad[i], &v)) {
            printf("accepted bad sum: %s\n", bad[i]);
            failures++;
        }
    srand(1);
    for (int i = 0; i < 100000; i++) {
        char e[41];
        int n = rand() % 40;
        for (int j = 0; j < n; j++)
            e[j] = "0123456789+-*/%() "[rand() % 18];
        e[n] = '\0';
        calc_eval(e, &v);
    }
    /* random keys through the whole interface, without reboot or shut down */
    for (int round = 0; round < 3000; round++) {
        static const int keys[] = { '1', '2', '3', '4', '\n', '\n', '\b', KEY_ESC, KEY_UP,
                                    KEY_DOWN, KEY_LEFT, KEY_RIGHT, 'n', 'd', 'y', 'x', ' ' };
        for (int j = 0; j < 60; j++) {
            int k = keys[rand() % 17];
            key(k == KEY_UP || k == KEY_DOWN ? KEY_LEFT : k);
        }
        run();
    }
    printf("%s\n", failures ? "TESTS FAILED" : "all tests passed");
    return failures != 0;
}
