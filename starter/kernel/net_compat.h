#ifndef STARTER_NET_COMPAT_H
#define STARTER_NET_COMPAT_H
#include <stddef.h>
#include <stdint.h>
#include "serial.h"
#include "fat32_vfs.h"

#ifndef typeof
#define typeof __typeof__
#endif

static uint8_t net_pool[131072];
static int net_pool_in_use = 0;

static inline uint32_t timer_ticks(void) {
    static uint32_t fallback_ticks = 0;
    return ++fallback_ticks;
}
static inline void task_idle(void) {
    __asm__ volatile ("pause");
}
static inline int keyboard_poll(void) {
    return 0;
}
static inline void vga_puts(const char *s) {
    (void)serial_write(s);
}
static inline void vga_putc(char c) {
    char buf[2] = { c, '\0' };
    (void)serial_write(buf);
}
static inline void vga_put_dec(uint32_t v) {
    char buf[16];
    int i = 0;
    if (v == 0) { vga_putc('0'); return; }
    while (v > 0 && i < 15) { buf[i++] = (char)('0' + (v % 10)); v /= 10; }
    while (i > 0) vga_putc(buf[--i]);
}
static inline void vga_put_hex(uint32_t v) {
    static const char hex[] = "0123456789abcdef";
    char buf[11];
    buf[0] = '0'; buf[1] = 'x';
    for (int i = 0; i < 8; ++i) buf[2 + i] = hex[(v >> ((7 - i) * 4)) & 0xFu];
    buf[10] = '\0';
    (void)serial_write(buf);
}
static inline void *kmalloc(size_t size) {
    if (net_pool_in_use || size > sizeof(net_pool)) return NULL;
    net_pool_in_use = 1;
    return net_pool;
}
static inline void kfree(void *ptr) {
    if (ptr == net_pool) net_pool_in_use = 0;
}
static inline void heap_trim(void) {}
#endif
