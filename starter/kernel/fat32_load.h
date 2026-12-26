#ifndef STARTER_FAT32_LOAD_H
#define STARTER_FAT32_LOAD_H
#include <stdint.h>
/* Read a whole root-directory file into a kmalloc'd buffer (the caller frees it).
 * A separate header because the FAT32 VFS names clash with the RAMFS ones. */
enum fat32_load_result { LOAD_OK, LOAD_OFFLINE, LOAD_MISSING, LOAD_SIZE, LOAD_MEMORY, LOAD_IO };
enum fat32_load_result fat32_load(const char *name, uint32_t limit, unsigned char **data, uint32_t *size);
#endif
