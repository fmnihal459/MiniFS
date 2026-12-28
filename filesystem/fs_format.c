#include <stdio.h>

#include "fs_format.h"
#include "fs_disk.h"
#include "fs_superblock.h"
#include "fs_bitmap.h"
#include "fs_inode.h"

int fs_format_filesystem(const char *path)
{
    if (path == NULL || path[0] == '\0')
        return -1;

    /* Create a fresh virtual disk */
    if (fs_create_disk(path) != 0)
        return -1;

    /* Initialize the superblock */
    if (fs_write_superblock(path) != 0)
        return -1;

    /* Initialize the allocation bitmap */
    if (fs_initialize_bitmap(path) != 0)
        return -1;

    /* Initialize the inode table and root inode */
    if (fs_initialize_inode_table(path) != 0)
        return -1;

    return 0;
}