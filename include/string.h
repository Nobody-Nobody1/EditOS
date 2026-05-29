#pragma once
#include <stdint.h>

// Basic string functions
uint32_t strlen(const char* s);
int strcmp(const char* a, const char* b);
int strncmp(const char* a, const char* b, uint32_t n);
char* strncpy(char* dest, const char* src, uint32_t n);

// Memory functions
void* memcpy(void* dest, const void* src, uint32_t n);
void* memset(void* dest, int value, uint32_t n);
void* memmove(void* dest, const void* src, uint32_t n);
int memcmp(const void* a, const void* b, uint32_t n);
char* strchr(const char* s, int c);
