#include <stdio.h>
#include "fs_config.h"

int main(void)
{
    printf("MiniFS Configuration Test\n");
    printf("-------------------------\n");

    printf("Disk size: %d bytes\n", FS_DISK_SIZE);
    printf("Block size: %d bytes\n", FS_BLOCK_SIZE);
    printf("Total blocks: %d\n", FS_TOTAL_BLOCKS);

    printf("Inode size: %d bytes\n", FS_INODE_SIZE);
    printf("Total inodes: %d\n", FS_INODE_COUNT);

    printf("Data starts at block: %d\n", FS_DATA_START_BLOCK);
    printf("Available data blocks: %d\n", FS_DATA_BLOCK_COUNT);

    printf("Actual inode structure size: %zu bytes\n", sizeof(FSInode));

    return 0;
}