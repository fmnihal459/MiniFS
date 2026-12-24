#ifndef FS_BITMAP_H
#define FS_BITMAP_H

#include <stdint.h>

int fs_initialize_bitmap(const char *path);
int fs_read_bitmap(const char *path, uint8_t *bitmap);

int fs_allocate_block(const char *path, uint32_t *block_out);
int fs_free_block(const char *path, uint32_t block);
int fs_is_block_used(const char *path, uint32_t block);

#endif