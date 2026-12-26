/* Spawns the big program through the syscall path and checks its exit code. */
#include "mini.h"
extern const unsigned char big_elf[], big_elf_end[];
int user_main(uint64_t root) {
    (void)root;
    size_t size = (size_t)(big_elf_end - big_elf);
    if (size <= 16u * 1024u) return 1;
    struct syscall_result r = syscall_invoke(SYS_PROCESS_SPAWN, (uintptr_t)big_elf, size, 0, 0, 0, 0);
    if (r.status) return 2;
    uint64_t child = r.value;
    r = syscall_invoke(SYS_OBJECT_WAIT, child, SIGNAL_EXITED, 500, 0, 0, 0);
    if (r.status) return 3;
    r = syscall_invoke(SYS_PROCESS_STATUS, child, 0, 0, 0, 0, 0);
    if (r.status || r.value) return 4;
    return syscall_invoke(SYS_HANDLE_CLOSE, child, 0, 0, 0, 0, 0).status ? 5 : 0;
}
