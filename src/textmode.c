#include "textmode.h"

static int tm_cursor_x = 0;
static int tm_cursor_y = 0;


void tm_clear(uint8_t attr) {
    uint16_t val = (uint16_t)(' ' | (attr << 8));
    for (int y = 0; y < TM_ROWS; y++) {
        for (int x = 0; x < TM_COLS; x++) {
            TM_FB[y * TM_COLS + x] = val;
        }
    }
}

void tm_putc_at(int x, int y, char c, uint8_t attr) {
    if (x < 0 || x >= TM_COLS || y < 0 || y >= TM_ROWS) return;
    TM_FB[y * TM_COLS + x] = (uint16_t)(c | (attr << 8));
}

uint16_t tm_get_cell(int x, int y) {
    if (x < 0 || x >= TM_COLS || y < 0 || y >= TM_ROWS) return 0;
    return TM_FB[y * TM_COLS + x];
}

void tm_set_cell(int x, int y, uint16_t cell) {
    if (x < 0 || x >= TM_COLS || y < 0 || y >= TM_ROWS) return;
    TM_FB[y * TM_COLS + x] = cell;
}

void tm_write_at(int x, int y, const char* s, uint8_t attr) {
    while (*s && x < TM_COLS) {
        tm_putc_at(x, y, *s, attr);
        x++;
        s++;
    }
}

void tm_draw_box(int x, int y, int w, int h, uint8_t attr) {
    char tl = '+', tr = '+', bl = '+', br = '+';
    char hline = '-', vline = '|';

    // top and bottom
    for (int xx = x; xx < x + w; xx++) {
        tm_putc_at(xx, y, hline, attr);
        tm_putc_at(xx, y + h - 1, hline, attr);
    }
    // sides
    for (int yy = y; yy < y + h; yy++) {
        tm_putc_at(x, yy, vline, attr);
        tm_putc_at(x + w - 1, yy, vline, attr);
    }
    // corners
    tm_putc_at(x, y, tl, attr);
    tm_putc_at(x + w - 1, y, tr, attr);
    tm_putc_at(x, y + h - 1, bl, attr);
    tm_putc_at(x + w - 1, y + h - 1, br, attr);
}

void tm_draw_window(int x, int y, int w, int h, const char* title, uint8_t attr_frame, uint8_t attr_title) {
    // frame
    tm_draw_box(x, y, w, h, attr_frame);

    // title bar (simple: overwrite top line inside frame)
    int title_y = y;
    for (int xx = x + 1; xx < x + w - 1; xx++) {
        tm_putc_at(xx, title_y, ' ', attr_title);
    }
    tm_write_at(x + 2, title_y, title, attr_title);
}

static void tm_scroll(void) {
    for (int y = 1; y < TM_ROWS; y++) {
        for (int x = 0; x < TM_COLS; x++) {
            TM_FB[(y - 1) * TM_COLS + x] = TM_FB[y * TM_COLS + x];
        }
    }

    // clear last line
    for (int x = 0; x < TM_COLS; x++) {
        TM_FB[(TM_ROWS - 1) * TM_COLS + x] = ' ' | (TM_LIGHT_GRAY << 8);
    }

    tm_cursor_y = TM_ROWS - 1;
}

void tm_write(const char* s, uint8_t attr) {
    while (*s) {
        if (*s == '\n') {
            tm_cursor_x = 0;
            tm_cursor_y++;
            if (tm_cursor_y >= TM_ROWS) tm_scroll();
        } else {
            tm_putc_at(tm_cursor_x, tm_cursor_y, *s, attr);
            tm_cursor_x++;
            if (tm_cursor_x >= TM_COLS) {
                tm_cursor_x = 0;
                tm_cursor_y++;
                if (tm_cursor_y >= TM_ROWS) tm_scroll();
            }
        }
        s++;
    }
}

void tm_write_line(const char* s, uint8_t attr) {
    tm_write(s, attr);
    tm_write("\n", attr);
}

extern char keyboard_getchar(void); // you must already have this

void tm_readline(char* buf, int max) {
    int i = 0;

    while (1) {
        char c = keyboard_getchar();

        if (c == '\n' || c == '\r') {
            tm_write("\n", TM_MAKE_ATTR(TM_WHITE, TM_BLUE));
            buf[i] = 0;
            return;
        }

        if (c == '\b') {
            if (i > 0) {
                i--;
                tm_cursor_x--;
                tm_putc_at(tm_cursor_x, tm_cursor_y, ' ', TM_MAKE_ATTR(TM_WHITE, TM_BLUE));
            }
            continue;
        }

        if (i < max - 1) {
            buf[i++] = c;
            char s[2] = {c, 0};
            tm_write(s, TM_MAKE_ATTR(TM_WHITE, TM_BLUE));
        }
    }
}