/* A small file list and text editor. Files live in memory only. */
#include "tui.h"

#define MAXFILES 10
#define NAMELEN  24
#define FILESIZE 4000
#define ED_W     74
#define ED_H     19

struct file {
    int used, len;
    char name[NAMELEN + 1];
    char data[FILESIZE];
};

static struct file files[MAXFILES] = {
    { 1, 67, "welcome.txt",
      "Welcome to SipisOS!\n\nFiles are kept in memory and vanish on reboot." },
};

/* Screen position of text offset `pos`, wrapping long lines */
static void locate(const struct file *f, int pos, int *row, int *col)
{
    int r = 0, c = 0;
    for (int i = 0; i < pos; i++) {
        if (f->data[i] == '\n' || ++c == ED_W) {
            r++;
            c = 0;
        }
    }
    *row = r;
    *col = c;
}

/* Closest offset to (row, col), or -1 if there is no such row */
static int offset_at(const struct file *f, int row, int col)
{
    int best = -1;
    for (int i = 0; i <= f->len; i++) {
        int r, c;
        locate(f, i, &r, &c);
        if (r == row && c <= col)
            best = i;
        if (r > row)
            break;
    }
    return best;
}

static void edit(struct file *f)
{
    int cur = f->len, top = 0;
    for (;;) {
        int crow, ccol;
        locate(f, cur, &crow, &ccol);
        if (crow < top)
            top = crow;
        if (crow >= top + ED_H)
            top = crow - ED_H + 1;

        tui_frame("Type to edit   Arrows: move   Esc: save and close");
        tui_window(2, 2, ED_W + 4, ED_H + 2, f->name);
        int r = 0, c = 0;
        for (int i = 0; i < f->len; i++) {
            char ch = f->data[i];
            if (ch != '\n' && r >= top && r < top + ED_H)
                tui_put(4 + c, 3 + r - top, ch, C_WIN);
            if (ch == '\n' || ++c == ED_W) {
                r++;
                c = 0;
            }
        }
        tui_show(4 + ccol, 3 + crow - top);

        int k = tui_wait_key();
        if (k == KEY_ESC)
            return;
        if (k == KEY_LEFT && cur > 0) {
            cur--;
        } else if (k == KEY_RIGHT && cur < f->len) {
            cur++;
        } else if (k == KEY_UP && crow > 0) {
            cur = offset_at(f, crow - 1, ccol);
        } else if (k == KEY_DOWN) {
            int p = offset_at(f, crow + 1, ccol);
            if (p >= 0)
                cur = p;
        } else if (k == '\b' && cur > 0) {
            for (int i = cur - 1; i < f->len - 1; i++)
                f->data[i] = f->data[i + 1];
            f->len--;
            cur--;
        } else if ((k == '\n' || (k >= 32 && k < 127)) && f->len < FILESIZE) {
            for (int i = f->len; i > cur; i--)
                f->data[i] = f->data[i - 1];
            f->data[cur++] = k;
            f->len++;
        }
    }
}

/* Ask for a name; returns 0 if cancelled */
static int ask_name(char *name)
{
    int n = 0;
    name[0] = '\0';
    for (;;) {
        tui_window(20, 9, 40, 5, "New file name");
        tui_text(23, 11, name, C_WIN);
        tui_show(23 + n, 11);
        int k = tui_wait_key();
        if (k == KEY_ESC)
            return 0;
        if (k == '\n' && n > 0)
            return 1;
        if (k == '\b' && n > 0)
            name[--n] = '\0';
        else if (k > 32 && k < 127 && n < NAMELEN) {
            name[n++] = k;
            name[n] = '\0';
        }
    }
}

void app_files(void)
{
    int sel = 0;
    const char *note = "";
    for (;;) {
        int index[MAXFILES], count = 0;
        for (int i = 0; i < MAXFILES; i++)
            if (files[i].used)
                index[count++] = i;
        if (sel >= count)
            sel = count ? count - 1 : 0;

        tui_frame("Enter: open   N: new   D: delete   Esc: back");
        tui_window(18, 4, 44, MAXFILES + 5, "Files");
        for (int i = 0; i < count; i++) {
            const struct file *f = &files[index[i]];
            uint8_t col = i == sel ? C_SEL : C_WIN;
            char size[12];
            tui_number(size, f->len);
            tui_fill(20, 6 + i, 40, 1, ' ', col);
            tui_text(21, 6 + i, f->name, col);
            tui_text(51, 6 + i, size, col);
            tui_text(52 + tui_strlen(size), 6 + i, "B", col);
        }
        if (!count)
            tui_text(21, 6, "No files. Press N to make one.", C_WIN);
        tui_text(21, 7 + MAXFILES, note, C_WIN);
        tui_show(-1, -1);

        int k = tui_wait_key();
        note = "";
        if (k == KEY_ESC)
            return;
        if (k == KEY_UP && sel > 0)
            sel--;
        else if (k == KEY_DOWN && sel + 1 < count)
            sel++;
        else if (k == '\n' && count)
            edit(&files[index[sel]]);
        else if ((k == 'd' || k == 'D') && count) {
            tui_text(21, 7 + MAXFILES, "Delete this file? (y/n)", C_WIN);
            tui_show(-1, -1);
            int a = tui_wait_key();
            if (a == 'y' || a == 'Y')
                files[index[sel]].used = 0;
        } else if (k == 'n' || k == 'N') {
            int slot = 0;
            while (slot < MAXFILES && files[slot].used)
                slot++;
            if (slot == MAXFILES) {
                note = "The file list is full.";
                continue;
            }
            if (ask_name(files[slot].name)) {
                files[slot].used = 1;
                files[slot].len = 0;
                edit(&files[slot]);
            }
        }
    }
}
