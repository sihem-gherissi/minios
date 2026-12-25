#ifndef STARTER_KHEAP_H
#define STARTER_KHEAP_H
#include <stddef.h>
/* Kernel heap inside the VM arena. Single CPU; IRQs are disabled internally.
 * Not callable from an ISR. Memory is 16-byte aligned and NOT zeroed. */
void *kmalloc(size_t size);       /* NULL if size is 0 or memory is exhausted. */
int kheap_free(void *pointer);    /* 0 for NULL, foreign, interior or double free. */
void kfree(void *pointer);
size_t kheap_mapped_pages(void);
int kheap_selftest(void);
#endif
