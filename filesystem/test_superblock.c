#include <stdio.h>
#include <string.h>
#include "fs_superblock.h"

int main(void)
{
    FSSuperblock sb = {0};

    memcpy(sb.magic, FS_MAGIC, sizeof(sb.magic));

    sb.version = FS_VERSION;
    sb.block_size = FS_BLOCK_SIZE;
    sb.total_blocks = FS_TOTAL_BLOCKS;
    sb.disk_size = FS_DISK_SIZE;

    sb.inode_count = FS_INODE_COUNT;
    sb.bitmap_start = FS_BITMAP_BLOCK;
    sb.bitmap_blocks = 1;

    sb.inode_table_start = FS_INODE_TABLE_START;
    sb.inode_table_blocks = FS_INODE_TABLE_BLOCKS;

    sb.data_start = FS_DATA_START_BLOCK;
    sb.data_block_count = FS_DATA_BLOCK_COUNT;

    sb.root_inode = FS_ROOT_INODE;
    sb.clean = 1;

    printf("MiniFS Superblock Test\n");
    printf("----------------------\n");

    printf("Magic: %.*s\n", 8, sb.magic);
    printf("Version: %u\n", sb.version);
    printf("Block size: %u bytes\n", sb.block_size);
    printf("Total blocks: %u\n", sb.total_blocks);
    printf("Disk size: %u bytes\n", sb.disk_size);
    printf("Data blocks: %u\n", sb.data_block_count);
    printf("Superblock size: %zu bytes\n", sizeof(sb));

    return 0;
}