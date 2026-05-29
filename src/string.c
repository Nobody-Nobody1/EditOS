#include "string.h"

int memcmp(const void* a, const void* b, uint32_t size) {
    const uint8_t* x = a;
    const uint8_t* y = b;
    for (uint32_t i = 0; i < size; i++) {
        if (x[i] != y[i])
            return x[i] - y[i];
    }
    return 0;
}

void* memcpy(void* dst, const void* src, uint32_t size) {
    uint8_t* d = dst;
    const uint8_t* s = src;
    for (uint32_t i = 0; i < size; i++)
        d[i] = s[i];
    return dst;
}

void* memset(void* dst, int value, uint32_t size) {
    uint8_t* d = dst;
    for (uint32_t i = 0; i < size; i++)
        d[i] = (uint8_t)value;
    return dst;
}

int strcmp(const char* a, const char* b) {
    while (*a && (*a == *b)) {
        a++;
        b++;
    }
    return *(const unsigned char*)a - *(const unsigned char*)b;
}

uint32_t strlen(const char* s) {
    uint32_t len = 0;
    while (s[len])
        len++;
    return len;
}

int strncmp(const char* a, const char* b, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        unsigned char ac = a[i];
        unsigned char bc = b[i];

        if (ac != bc)
            return ac - bc;

        if (ac == '\0')
            return 0;
    }
    return 0;
}

#include <stdint.h>

char* strncpy(char* dest, const char* src, uint32_t n) {
    uint32_t i = 0;
    for (; i < n && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    for (; i < n; i++) {
        dest[i] = '\0';
    }
    return dest;
}
