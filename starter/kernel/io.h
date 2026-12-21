#ifndef STARTER_IO_H
#define STARTER_IO_H
#include <stdint.h>
static inline void out8(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" :: "a"(value), "Nd"(port) : "memory");
}
static inline uint8_t in8(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port) : "memory");
    return value;
}
static inline void out16(uint16_t port, uint16_t value) {
    __asm__ volatile ("outw %0, %1" :: "a"(value), "Nd"(port) : "memory");
}
static inline uint16_t in16(uint16_t port) {
    uint16_t value;
    __asm__ volatile ("inw %1, %0" : "=a"(value) : "Nd"(port) : "memory");
    return value;
}
static inline void out32(uint16_t port, uint32_t value) {
    __asm__ volatile ("outl %0, %1" :: "a"(value), "Nd"(port) : "memory");
}
static inline uint32_t in32(uint16_t port) {
    uint32_t value;
    __asm__ volatile ("inl %1, %0" : "=a"(value) : "Nd"(port) : "memory");
    return value;
}
static inline void outb(uint16_t port, uint8_t value) { out8(port, value); }
static inline uint8_t inb(uint16_t port) { return in8(port); }
static inline void outw(uint16_t port, uint16_t value) { out16(port, value); }
static inline uint16_t inw(uint16_t port) { return in16(port); }
static inline void outl(uint16_t port, uint32_t value) { out32(port, value); }
static inline uint32_t inl(uint16_t port) { return in32(port); }
static inline void io_wait(void) { out8(0x80, 0); }
#endif
