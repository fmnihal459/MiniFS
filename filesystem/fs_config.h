#ifndef FS_CONFIG_H
#define FS_CONFIG_H

#include <stdint.h>

/* Virtual disk configuration */
#define FS_DISK_SIZE          (32 * 1024 * 1024)
#define FS_BLOCK_SIZE         4096
#define FS_TOTAL_BLOCKS       (FS_DISK_SIZE / FS_BLOCK_SIZE)

/* Disk layout */
#define FS_SUPERBLOCK_BLOCK   0
#define FS_BITMAP_BLOCK       1
#define FS_INODE_TABLE_START  2

/* Inode configuration */
#define FS_INODE_SIZE         128
#define FS_INODE_COUNT        128
#define FS_INODE_TABLE_BLOCKS 4

/* Data area */
#define FS_DATA_START_BLOCK   6
#define FS_DATA_BLOCK_COUNT   (FS_TOTAL_BLOCKS - FS_DATA_START_BLOCK)

/* File addressing */
#define FS_DIRECT_POINTERS    12
#define FS_ROOT_INODE         0

/* Inode types */
#define FS_TYPE_FREE          0
#define FS_TYPE_FILE          1
#define FS_TYPE_DIRECTORY     2

/*
 * MiniFS inode structure.
 * Each inode occupies exactly 128 bytes.
 */
typedef struct
{
    uint8_t type;
    uint8_t flags;
    uint16_t permissions;

    uint64_t size;
    uint64_t created_at;
    uint64_t modified_at;

    uint32_t direct[FS_DIRECT_POINTERS];

    uint32_t single_indirect;
    uint32_t double_indirect;
    uint32_t parent_inode;

    uint8_t reserved[36];

} FSInode;

/* Ensure the inode structure has the expected size. */
_Static_assert(sizeof(FSInode) == FS_INODE_SIZE,
               "FSInode must be exactly 128 bytes");

#endif
