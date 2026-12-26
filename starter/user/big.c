/* Exercises the per-process limits: an image over 16 KiB, 512 KiB of BSS and
 * several stack pages. Returns 0 on success, or the number of the failed check. */
#include "mini.h"
#define DATA_BYTES (20u * 1024u)
#define BSS_BYTES (512u * 1024u)
static const volatile unsigned char table[DATA_BYTES] = {[0] = 0x5a, [DATA_BYTES - 1] = 0xa5};
static volatile unsigned char heap[BSS_BYTES];
int user_main(uint64_t root) {
    (void)root;
    volatile unsigned char stack[12 * 1024];
    if (table[0] != 0x5a || table[DATA_BYTES - 1] != 0xa5) return 1;
    for (unsigned i = 0; i < BSS_BYTES; i += 4096) if (heap[i]) return 2;
    for (unsigned i = 0; i < BSS_BYTES; i += 4096) heap[i] = (unsigned char)(i >> 12);
    for (unsigned i = 0; i < sizeof(stack); i += 512) stack[i] = (unsigned char)(i >> 9);
    for (unsigned i = 0; i < BSS_BYTES; i += 4096) if (heap[i] != (unsigned char)(i >> 12)) return 3;
    for (unsigned i = 0; i < sizeof(stack); i += 512) if (stack[i] != (unsigned char)(i >> 9)) return 4;
    return 0;
}
