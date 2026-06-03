#include <stdint.h>
#include "mouse.h"
#include "textmode.h"

// simple I/O helpers
static inline uint8_t inb(uint16_t port) {
    uint8_t val;
    __asm__ volatile ("inb %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

int mouse_cell_x = TM_COLS / 2;
int mouse_cell_y = TM_ROWS / 2;
uint8_t mouse_buttons = 0;

static int mouse_px = 320 / 2;  // arbitrary pixel-ish space
static int mouse_py = 200 / 2;

static uint8_t packet[3];
static int packet_index = 0;

static void mouse_wait_write(void) {
    while (inb(0x64) & 0x02) { }
}

static void mouse_wait_read(void) {
    while (!(inb(0x64) & 0x01)) { }
}

static void mouse_write(uint8_t val) {
    mouse_wait_write();
    outb(0x64, 0xD4);
    mouse_wait_write();
    outb(0x60, val);
}

static uint8_t mouse_read(void) {
    mouse_wait_read();
    return inb(0x60);
}

void mouse_init(void) {
    // enable auxiliary device
    mouse_wait_write();
    outb(0x64, 0xA8);

    // enable mouse interrupts in controller (we won't use real IRQs, but this is standard)
    mouse_wait_write();
    outb(0x64, 0x20);
    mouse_wait_read();
    uint8_t status = inb(0x60);
    status |= 0x02;
    status &= ~0x20;
    mouse_wait_write();
    outb(0x64, 0x60);
    mouse_wait_write();
    outb(0x60, status);

    // default settings
    mouse_write(0xF6);
    mouse_read(); // ACK

    // enable streaming
    mouse_write(0xF4);
    mouse_read(); // ACK
}

void mouse_poll(void) {
    // check if there's data
    if (!(inb(0x64) & 0x01)) return;

    uint8_t data = inb(0x60);
    packet[packet_index++] = data;

    if (packet_index < 3) return;
    packet_index = 0;

    uint8_t b = packet[0];
    int dx = (int8_t)packet[1];
    int dy = (int8_t)packet[2];

    mouse_buttons = b & 0x07;

    mouse_px += dx;
    mouse_py -= dy;

    if (mouse_px < 0) mouse_px = 0;
    if (mouse_py < 0) mouse_py = 0;
    if (mouse_px > 639) mouse_px = 639;
    if (mouse_py > 399) mouse_py = 399;

    mouse_cell_x = mouse_px / 8;
    mouse_cell_y = mouse_py / 16;
    if (mouse_cell_x >= TM_COLS) mouse_cell_x = TM_COLS - 1;
    if (mouse_cell_y >= TM_ROWS) mouse_cell_y = TM_ROWS - 1;
}