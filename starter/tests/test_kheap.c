#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define KHEAP_HOST_TEST
static unsigned char arena[512 * 4096] __attribute__((aligned(4096)));
#define KHEAP_BASE ((uintptr_t)arena)
#include "../kernel/kheap.c"

static unsigned char live[512];
static unsigned frames, limit = 512;
int vm_alloc_page(uint64_t va) {
    size_t i = (va - (uintptr_t)arena) / 4096;
    if (frames >= limit || i >= 512 || live[i]) return 0;
    live[i] = 1; frames++; memset(arena + i * 4096, 0, 4096);
    return 1;
}
int vm_free_page(uint64_t va) {
    size_t i = (va - (uintptr_t)arena) / 4096;
    if (i >= 512 || !live[i]) return 0;
    live[i] = 0; frames--; memset(arena + i * 4096, 0xAA, 4096);
    return 1;
}
uint64_t pmm_free_count(void) { return 512 - frames; }

int main(void) {
    assert(kheap_selftest());
    limit = 2;
    assert(!kmalloc(3 * 4096) && !frames); /* Failed growth rolls back. */
    limit = 512;
    static struct { unsigned char *p; size_t n; unsigned char tag; } slot[64];
    srand(1);
    for (unsigned step = 0; step < 100000; step++) {
        unsigned i = (unsigned)rand() % 64;
        if (slot[i].p) {
            for (size_t j = 0; j < slot[i].n; j++) assert(slot[i].p[j] == slot[i].tag);
            assert(kheap_free(slot[i].p) && !kheap_free(slot[i].p));
            slot[i].p = NULL;
        } else {
            slot[i].n = 1 + (unsigned)rand() % (step % 97 ? 512 : 40000);
            slot[i].tag = (unsigned char)step;
            slot[i].p = kmalloc(slot[i].n);
            if (slot[i].p) memset(slot[i].p, slot[i].tag, slot[i].n);
        }
        assert(frames == kheap_mapped_pages());
    }
    for (unsigned i = 0; i < 64; i++) if (slot[i].p) assert(kheap_free(slot[i].p));
    assert(!frames && !head && !tail);
    puts("PASS kheap host: split/coalesce/trim, bad frees, rollback, 100000 operations");
    return 0;
}
