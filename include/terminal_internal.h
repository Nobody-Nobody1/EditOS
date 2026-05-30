// terminal_internal.h
#pragma once
#include <stdint.h>
#include "screen.h"
#include "keyboard.h"
#include "filesystem.h"
#include "string.h"
#include "editor.h"

// shared globals
extern char input_buffer[256];
extern char current_path[128];
extern uint32_t current_directory;
extern uint32_t previous_directory;

// shared helpers
void build_current_path(void);
void print_prompt(void);
int resolve_path(const char* path, uint32_t* out_index);
void split_path_dir_base(const char* path, char* dir, char* base);
void print_tree(uint32_t dir, int depth);
int count_files_in_dir(uint32_t dir_index);
void recursive_delete(uint32_t dir_index);