#ifndef MOUSE_H
#define MOUSE_H

#include <stdint.h>

extern int mouse_cell_x;
extern int mouse_cell_y;
extern uint8_t mouse_buttons;

void mouse_init(void);
void mouse_poll(void);

#endif