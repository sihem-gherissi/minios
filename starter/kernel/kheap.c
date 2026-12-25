#include "kheap.h"
#include "vmm.h"

/* Arena pages 0 and 511 stay unmapped by the heap and act as guards. */
#ifndef KHEAP_BASE
#define KHEAP_BASE (VM_ARENA + PAGE_SIZE)
#endif
#define KHEAP_PAGES (VM_ARENA_PAGES - 2u)
#define ALIGN 16u
#define USED UINT64_C(0x55aa5eed0badc0de)
#define IDLE UINT64_C(0x1d1eb10c0badc0de)

/* Blocks are contiguous: the next header follows this block's payload. */
struct block { struct block *prev; uint64_t size, state, pad; };
_Static_assert(sizeof(struct block) % ALIGN == 0, "header alignment");

static struct block *head, *tail;
static size_t mapped;

static uint64_t lock(void) {
#ifdef KHEAP_HOST_TEST
    return 0;
#else
    uint64_t flags;
    __asm__ volatile ("pushfq; pop %0; cli" : "=r"(flags) :: "memory");
    return flags;
#endif
}
static void unlock(uint64_t flags) {
#ifdef KHEAP_HOST_TEST
    (void)flags;
#else
    if (flags & 512) __asm__ volatile ("sti" ::: "memory");
#endif
}
static struct block *next_of(struct block *b) {
    return b == tail ? NULL : (struct block *)((unsigned char *)(b + 1) + b->size);
}
static void split(struct block *b, size_t size) {
    if (b->size - size < sizeof(*b) + ALIGN) return;
    struct block *rest = (struct block *)((unsigned char *)(b + 1) + size);
    *rest = (struct block){ .prev = b, .size = b->size - size - sizeof(*b), .state = IDLE };
    if (b == tail) tail = rest;
    else next_of(b)->prev = rest;
    b->size = size;
}
static void unmap_from(size_t keep) {
    while (mapped > keep) {
        mapped--;
        (void)vm_free_page(KHEAP_BASE + mapped * PAGE_SIZE);
    }
}
/* Extend the heap so that it ends in a free block of at least size bytes. */
static struct block *grow(size_t size) {
    int extend = tail && tail->state == IDLE;
    size_t need = extend ? size - tail->size : size + sizeof(struct block);
    size_t pages = (need + PAGE_SIZE - 1) / PAGE_SIZE, old = mapped;
    if (pages > KHEAP_PAGES - mapped) return NULL;
    for (size_t i = 0; i < pages; i++) {
        if (!vm_alloc_page(KHEAP_BASE + mapped * PAGE_SIZE)) { unmap_from(old); return NULL; }
        mapped++;
    }
    if (extend) { tail->size += pages * PAGE_SIZE; return tail; }
    struct block *b = (struct block *)(uintptr_t)(KHEAP_BASE + old * PAGE_SIZE);
    *b = (struct block){ .prev = tail, .size = pages * PAGE_SIZE - sizeof(*b), .state = IDLE };
    if (!head) head = b;
    tail = b;
    return b;
}
void *kmalloc(size_t size) {
    if (!size || size > (size_t)KHEAP_PAGES * PAGE_SIZE - sizeof(struct block)) return NULL;
    size = (size + ALIGN - 1) & ~(size_t)(ALIGN - 1);
    uint64_t flags = lock();
    struct block *b = head;
    while (b && (b->state != IDLE || b->size < size)) b = next_of(b);
    if (!b) b = grow(size);
    if (b) { split(b, size); b->state = USED; }
    unlock(flags);
    return b ? b + 1 : NULL;
}
/* Return whole pages above the last used block to the frame allocator. */
static void trim(void) {
    if (!tail || tail->state != IDLE) return;
    if (tail == head) { head = tail = NULL; unmap_from(0); return; }
    uintptr_t end = (uintptr_t)(tail + 1) + ALIGN;
    size_t keep = (end - (uintptr_t)KHEAP_BASE + PAGE_SIZE - 1) / PAGE_SIZE;
    if (keep >= mapped) return;
    tail->size -= (mapped - keep) * PAGE_SIZE;
    unmap_from(keep);
}
int kheap_free(void *pointer) {
    if (!pointer) return 0;
    uint64_t flags = lock();
    struct block *b = head;
    /* Walk the list so a bad pointer is never dereferenced. */
    while (b && (void *)(b + 1) != pointer) b = next_of(b);
    int ok = b && b->state == USED;
    if (ok) {
        b->state = IDLE;
        struct block *n = next_of(b);
        if (n && n->state == IDLE) {
            b->size += sizeof(*n) + n->size;
            if (n == tail) tail = b;
            else next_of(n)->prev = b;
        }
        struct block *p = b->prev;
        if (p && p->state == IDLE) {
            p->size += sizeof(*b) + b->size;
            if (b == tail) tail = p;
            else next_of(b)->prev = p;
        }
        trim();
    }
    unlock(flags);
    return ok;
}
void kfree(void *pointer) { (void)kheap_free(pointer); }
size_t kheap_mapped_pages(void) { return mapped; }

int kheap_selftest(void) {
    uint64_t before = pmm_free_count();
    unsigned char *a = kmalloc(24), *b = kmalloc(3 * PAGE_SIZE), *c = kmalloc(100);
    if (!a || !b || !c || ((uintptr_t)a | (uintptr_t)b | (uintptr_t)c) % ALIGN) return 0;
    a[0] = 1; b[3 * PAGE_SIZE - 1] = 2; c[99] = 3;
    if (!kheap_free(b) || kheap_free(b) || kheap_free(a + ALIGN)) return 0;
    if (kmalloc(64) != b) return 0; /* The hole is reused. */
    if (!kheap_free(b) || !kheap_free(a) || !kheap_free(c)) return 0;
    return !mapped && pmm_free_count() == before && !kmalloc(0) && !kmalloc((size_t)-1);
}
