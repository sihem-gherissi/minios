#ifndef STARTER_NET_COMPAT_H
#define STARTER_NET_COMPAT_H
#include <stdint.h>
#include "interrupts.h"
#include "serial.h"
#include "vmm.h"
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

#define NET_VM_BASE (VM_ARENA + ((uint64_t)256u * 4096u))
#define NET_VM_MAX_PAGES 256u

extern size_t net_alloc_pages;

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
static inline void *kmalloc(size_t size) {
    if (net_alloc_pages || size == 0) return NULL;
    size_t pages = (size + 4095u) / 4096u;
    if (pages > NET_VM_MAX_PAGES) return NULL;
    uint64_t flags = net_irq_save();
    for (size_t i = 0; i < pages; ++i) {
        if (!vm_alloc_page(NET_VM_BASE + (uint64_t)i * 4096u)) {
            while (i > 0) {
                --i;
                (void)vm_free_page(NET_VM_BASE + (uint64_t)i * 4096u);
            }
            net_irq_restore(flags);
            return NULL;
        }
    }
    net_alloc_pages = pages;
    net_irq_restore(flags);
    return (void *)(uintptr_t)NET_VM_BASE;
}
static inline void kfree(void *ptr) {
    if (ptr != (void *)(uintptr_t)NET_VM_BASE || !net_alloc_pages) return;
    uint64_t flags = net_irq_save();
    for (size_t i = 0; i < net_alloc_pages; ++i) {
        (void)vm_free_page(NET_VM_BASE + (uint64_t)i * 4096u);
    }
    net_alloc_pages = 0;
    net_irq_restore(flags);
}
static inline void heap_trim(void) {}
#endif
