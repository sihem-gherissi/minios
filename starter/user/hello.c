/* A program loaded from the FAT32 disk: prints a greeting and writes hello.txt. */
#include "mini.h"
int user_main(uint64_t root) {
    mini_init(root);
    static const char text[] = "hello from disk\n";
    if (print(text)) return 1;
    /* A handle without CAP_CONSOLE must not be able to print. */
    struct syscall_result quiet = syscall_invoke(SYS_HANDLE_CLONE, root, CAP_READ, 0, 0, 0, 0);
    if (quiet.status) return 2;
    if (syscall_invoke(SYS_CONSOLE_WRITE, quiet.value, (uintptr_t)text, 1, 0, 0, 0).status != SYS_EACCESS) return 3;
    int file = open("hello.txt", O_WRONLY | O_CREAT);
    if (file < 0) return 4;
    if (write(file, text, sizeof(text) - 1) != (ssize_t)(sizeof(text) - 1)) return 5;
    return close(file) ? 6 : 0;
}
