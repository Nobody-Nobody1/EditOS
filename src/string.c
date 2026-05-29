#include <stdint.h>
#include <stddef.h>

// ---------------------------------------------------------
// strlen
// ---------------------------------------------------------
uint32_t strlen(const char* s) {
    uint32_t i = 0;
    while (s[i] != '\0') i++;
    return i;
}

// ---------------------------------------------------------
// strcmp
// ---------------------------------------------------------
int strcmp(const char* a, const char* b) {
    while (*a && (*a == *b)) {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

// ---------------------------------------------------------
// strncmp
// ---------------------------------------------------------
int strncmp(const char* a, const char* b, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        if (a[i] != b[i])
            return (unsigned char)a[i] - (unsigned char)b[i];
        if (a[i] == '\0')
            return 0;
    }
    return 0;
}

// ---------------------------------------------------------
// memcpy
// ---------------------------------------------------------
void* memcpy(void* dest, const void* src, uint32_t n) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;

    for (uint32_t i = 0; i < n; i++)
        d[i] = s[i];

    return dest;
}

// ---------------------------------------------------------
// memset
// ---------------------------------------------------------
void* memset(void* dest, int value, uint32_t n) {
    uint8_t* d = (uint8_t*)dest;

    for (uint32_t i = 0; i < n; i++)
        d[i] = (uint8_t)value;

    return dest;
}

// ---------------------------------------------------------
// strncpy
// ---------------------------------------------------------
char* strncpy(char* dest, const char* src, uint32_t n) {
    uint32_t i = 0;

    for (; i < n && src[i] != '\0'; i++)
        dest[i] = src[i];

    for (; i < n; i++)
        dest[i] = '\0';

    return dest;
}

// ---------------------------------------------------------
// memmove (handles overlapping regions)
// ---------------------------------------------------------
void* memmove(void* dest, const void* src, uint32_t n) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;

    if (d == s || n == 0)
        return dest;

    if (d < s) {
        // Copy forward
        for (uint32_t i = 0; i < n; i++)
            d[i] = s[i];
    } else {
        // Copy backward
        for (uint32_t i = n; i > 0; i--)
            d[i - 1] = s[i - 1];
    }

    return dest;
}

// ---------------------------------------------------------
// memcmp
// ---------------------------------------------------------
int memcmp(const void* a, const void* b, uint32_t n) {
    const uint8_t* p1 = (const uint8_t*)a;
    const uint8_t* p2 = (const uint8_t*)b;

    for (uint32_t i = 0; i < n; i++) {
        if (p1[i] != p2[i])
            return (int)p1[i] - (int)p2[i];
    }

    return 0;
}

char* strchr(const char* s, int c) {
    while (*s) {
        if (*s == (char)c)
            return (char*)s;
        s++;
    }
    return NULL;
}
