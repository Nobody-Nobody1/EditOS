#include <stdint.h>
#include "textmode.h"
#include "mouse.h"

static int cursor_x = 0, cursor_y = 0;
static uint16_t cursor_saved_cell = 0;
static int cursor_has_saved = 0;

void gui_cursor_erase(void) {
    if (!cursor_has_saved) return;
    tm_set_cell(cursor_x, cursor_y, cursor_saved_cell);
    cursor_has_saved = 0;
}

void gui_cursor_draw(void) {
    cursor_x = mouse_cell_x;
    cursor_y = mouse_cell_y;

    // Save the cell under the cursor
    cursor_saved_cell = tm_get_cell(cursor_x, cursor_y);
    cursor_has_saved = 1;

    // Draw a bright block cursor (always visible)
    tm_set_cell(cursor_x, cursor_y,
        (uint16_t)(' ' | (TM_MAKE_ATTR(TM_WHITE, TM_RED) << 8)));
}

int gui_point_in_rect(int x, int y, int rx, int ry, int rw, int rh) {
    return (x >= rx && x < rx + rw && y >= ry && y < ry + rh);
}