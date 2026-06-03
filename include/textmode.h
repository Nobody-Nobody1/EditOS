#ifndef TEXTMODE_H
#define TEXTMODE_H

#include <stdint.h>

#define TM_COLS 80
#define TM_ROWS 25
#define TM_FB   ((uint16_t*)0xB8000)

#define TM_MAKE_ATTR(fg, bg) ((uint8_t)((fg) | ((bg) << 4)))

enum {
    TM_BLACK = 0,
    TM_BLUE = 1,
    TM_GREEN = 2,
    TM_CYAN = 3,
    TM_RED = 4,
    TM_MAGENTA = 5,
    TM_BROWN = 6,
    TM_LIGHT_GRAY = 7,
    TM_DARK_GRAY = 8,
    TM_LIGHT_BLUE = 9,
    TM_LIGHT_GREEN = 10,
    TM_LIGHT_CYAN = 11,
    TM_LIGHT_RED = 12,
    TM_LIGHT_MAGENTA = 13,
    TM_YELLOW = 14,
    TM_WHITE = 15
};

void tm_clear(uint8_t attr);
void tm_putc_at(int x, int y, char c, uint8_t attr);
uint16_t tm_get_cell(int x, int y);
void tm_set_cell(int x, int y, uint16_t cell);
void tm_write_at(int x, int y, const char* s, uint8_t attr);

void tm_draw_box(int x, int y, int w, int h, uint8_t attr);
void tm_draw_window(int x, int y, int w, int h, const char* title, uint8_t attr_frame, uint8_t attr_title);

void tm_write(const char* s, uint8_t attr);
void tm_write_line(const char* s, uint8_t attr);
void tm_readline(char* buf, int max);

#endif