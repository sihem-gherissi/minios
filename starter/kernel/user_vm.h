#ifndef STARTER_USER_VM_H
#define STARTER_USER_VM_H
#include "vmm.h"
#define USER_BASE UINT64_C(0x40000000)
/* One page table: up to 512 pages fit without further table frames.
 * Top of the space: the stack, with one unmapped guard page below it. */
#define USER_PAGES 256u
#define USER_STACK_PAGES 4u
#define USER_IMAGE_PAGES (USER_PAGES - USER_STACK_PAGES - 1u)
#define USER_END (USER_BASE + USER_PAGES * PAGE_SIZE)
#define PTE_USER UINT64_C(4)
struct user_space {
    uint64_t tables[4]; /* private PML4, PDPT, PD, PT */
    uint64_t saved[USER_PAGES];
    int snapshot;
};
int vm_space_create(struct user_space *);
void vm_space_select(struct user_space *); /* Kernel CR3 must be active. */
void vm_space_enter(void); /* IF=0, current selected space. */
void vm_space_kernel(void); /* IF=0, restores kernel-only root. */
void vm_space_destroy(struct user_space *); /* Detached space only, IF=0. */
int vm_user_map(unsigned index, uint64_t flags);
void vm_user_clear(void);
int vm_user_read(void *, uint64_t address, size_t);
int vm_user_write(uint64_t address, const void *, size_t);
int vm_user_check(uint64_t address, size_t, int write);
int vm_user_prepare(uint64_t address, size_t);
void *vm_user_physical(unsigned index);
int vm_snapshot_begin(void);
void vm_snapshot_end(int rollback);
int vm_user_cow(uint64_t address);
#endif
