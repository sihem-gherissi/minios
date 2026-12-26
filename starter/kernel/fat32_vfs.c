#include "fat32.h"
#include "fat32_vfs.h"
#include "fat32_load.h"
#include "kheap.h"

int fat32_fs_stat(const char *path, struct fs_stat *out) {
    if (!fat32_ready() || !fat32_ops.stat) return -1;
    return fat32_ops.stat(path, out);
}
int fat32_fs_open(struct file_handle *f, const char *path, uint32_t flags) {
    if (!fat32_ready() || !fat32_ops.open) return -1;
    return fat32_ops.open(f, path, flags);
}
int fat32_fs_write(struct file_handle *f, const void *in, uint32_t len) {
    if (!fat32_ready() || !fat32_ops.write) return -1;
    return fat32_ops.write(f, in, len);
}
int fat32_fs_close(struct file_handle *f) {
    if (!fat32_ready() || !fat32_ops.close) return -1;
    return fat32_ops.close(f);
}
void fat32_fs_list(void) {
    if (!fat32_ready() || !fat32_ops.list) return;
    fat32_ops.list();
}

enum fat32_load_result fat32_load(const char *name, uint32_t limit, unsigned char **data, uint32_t *size) {
    struct fs_stat info;
    struct file_handle file;
    if (!fat32_ready()) return LOAD_OFFLINE;
    if (fat32_fs_stat(name, &info)) return LOAD_MISSING;
    if (!info.size || info.size > limit) return LOAD_SIZE;
    unsigned char *buffer = kmalloc(info.size);
    if (!buffer) return LOAD_MEMORY;
    int complete = 0;
    if (!fat32_fs_open(&file, name, 0)) {
        complete = fat32_ops.read(&file, buffer, info.size) == (int)info.size;
        (void)fat32_fs_close(&file);
    }
    if (!complete) { kfree(buffer); return LOAD_IO; }
    *data = buffer; *size = info.size;
    return LOAD_OK;
}
