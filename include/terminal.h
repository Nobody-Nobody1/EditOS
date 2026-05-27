#pragma once
#include <stdint.h>

void terminal_init(void);
void terminal_run(void);
void terminal_readline(char* buffer, int max);
void terminal_print_uint(uint32_t n);
