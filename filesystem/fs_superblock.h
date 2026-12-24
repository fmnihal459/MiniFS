#ifndef FS_SUPERBLOCK_H
#define FS_SUPERBLOCK_H

#include <stdint.h>
#include "fs_config.h"

/* Filesystem identification */
#define FS_MAGIC "MINIFS01"
#define FS_VERSION 1

/*
 * Superblock structure.
 * Stores information about the entire filesystem.
 */
typedef struct
{
    char magic[8];

    uint32_t version;
    uint32_t block_size;
    uint32_t total_blocks;
    uint32_t disk_size;

    uint32_t free_blocks;
    uint32_t inode_count;
    uint32_t free_inodes;

    uint32_t bitmap_start;
    uint32_t bitmap_blocks;

    uint32_t inode_table_start;
    uint32_t inode_table_blocks;

    uint32_t data_start;
    uint32_t data_block_count;

    uint32_t root_inode;
    uint32_t clean;

    uint8_t reserved[60];

} FSSuperblock;

/* Ensure the superblock occupies exactly 128 bytes. */
_Static_assert(sizeof(FSSuperblock) == 128,
               "FSSuperblock must be exactly 128 bytes");


int fs_write_superblock(const char *path);
int fs_read_superblock(const char *path, FSSuperblock *sb);
int fs_update_free_blocks(const char *path, int change);

#endif