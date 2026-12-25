#ifndef STARTER_NET_COMPAT_H
#define STARTER_NET_COMPAT_H
#include <stdint.h>
#include "interrupts.h"
#include "serial.h"
#include "vmm.h"
#include "kheap.h"
#include "fat32_vfs.h"
int fat32_fs_stat(const char *path, struct fs_stat *out);
int fat32_fs_open(struct file_handle *f, const char *path, uint32_t flags);
int fat32_fs_write(struct file_handle *f, const void *in, uint32_t len);
int fat32_fs_close(struct file_handle *f);
#define fs_stat(p, o) fat32_fs_stat((p), (o))
#define fs_open(f, p, fl) fat32_fs_open((f), (p), (fl))
#define fs_write(f, i, l) fat32_fs_write((f), (i), (l))
#define fs_close(f) fat32_fs_close((f))

#ifndef typeof
#define typeof __typeof__
#endif

static inline uint64_t net_irq_save(void) {
    uint64_t flags;
    __asm__ volatile ("pushfq; pop %0; cli" : "=r"(flags) :: "memory");
    return flags;
}
static inline void net_irq_restore(uint64_t flags) {
    if (flags & 0x200u) __asm__ volatile ("sti" ::: "memory");
}
static inline uint32_t timer_ticks(void) {
    return (uint32_t)timer_now();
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
#endif
