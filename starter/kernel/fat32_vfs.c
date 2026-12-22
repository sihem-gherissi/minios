#include "fat32.h"
#include "fat32_vfs.h"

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
