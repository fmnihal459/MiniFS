#include <stdio.h>

#include "fs_superblock.h"

int main(void)
{
    FSSuperblock sb;

    if (fs_read_superblock("storage/virtual_disk.img", &sb) != 0)
    {
        printf("Superblock verification failed!\n");
        return 1;
    }

    printf("Superblock Read Test\n");
    printf("--------------------\n");

    printf("Magic: %.*s\n", 8, sb.magic);
    printf("Version: %u\n", sb.version);
    printf("Block size: %u bytes\n", sb.block_size);
    printf("Total blocks: %u\n", sb.total_blocks);
    printf("Disk size: %u bytes\n", sb.disk_size);
    printf("Free blocks: %u\n", sb.free_blocks);
    printf("Total inodes: %u\n", sb.inode_count);
    printf("Free inodes: %u\n", sb.free_inodes);
    printf("Data starts at block: %u\n", sb.data_start);
    printf("Data blocks: %u\n", sb.data_block_count);

    printf("\nSuperblock verification successful!\n");

    return 0;
}