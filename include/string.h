#pragma once
#include <stdint.h>

int memcmp(const void* a, const void* b, uint32_t size);
void* memcpy(void* dst, const void* src, uint32_t size);
void* memset(void* dst, int value, uint32_t size);
int strcmp(const char* a, const char* b);
uint32_t strlen(const char* s);
int strncmp(const char* a, const char* b, uint32_t n);
char* strncpy(char* dest, const char* src, uint32_t n);