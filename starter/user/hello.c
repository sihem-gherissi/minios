/* A program loaded from the FAT32 disk: writes hello.txt into the RAM filesystem. */
#include "mini.h"
int user_main(uint64_t root) {
    mini_init(root);
    static const char text[] = "hello from disk\n";
    int file = open("hello.txt", O_WRONLY | O_CREAT);
    if (file < 0) return 1;
    if (write(file, text, sizeof(text) - 1) != (ssize_t)(sizeof(text) - 1)) return 2;
    return close(file) ? 3 : 0;
}
