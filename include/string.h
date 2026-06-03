#ifndef STRING_H
#define STRING_H

#include <stddef.h>

size_t strlen(const char* s);
int strcmp(const char* a, const char* b);
char* strcpy(char* dst, const char* src);
void* memset(void* dst, int val, size_t n);
int strncmp(const char* a, const char* b, size_t n);
char* strchr(const char* s, int c);

#endif