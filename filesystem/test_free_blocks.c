#include <stdio.h>
#include <stdint.h>

#include "fs_bitmap.h"
#include "fs_superblock.h"
#include "fs_format.h"

int main(void)
{
    const char *path = "storage/virtual_disk.img";

    FSSuperblock sb;
    uint32_t block1, block2;

    printf("Free Block Counter Test\n");
    printf("-----------------------\n");

    if (fs_format_filesystem(path) != 0)
{
    printf("Filesystem formatting failed!\n");
    return 1;
}

    if (fs_read_superblock(path, &sb) != 0)
        return 1;

    printf("Initial free blocks: %u\n", sb.free_blocks);

    if (fs_allocate_block(path, &block1) != 0)
        return 1;

    if (fs_read_superblock(path, &sb) != 0)
        return 1;

    printf("After first allocation: %u\n", sb.free_blocks);

    if (fs_allocate_block(path, &block2) != 0)
        return 1;

    if (fs_read_superblock(path, &sb) != 0)
        return 1;

    printf("After second allocation: %u\n", sb.free_blocks);

    if (fs_free_block(path, block1) != 0)
        return 1;

    if (fs_read_superblock(path, &sb) != 0)
        return 1;

    printf("After freeing first block: %u\n", sb.free_blocks);

    if (fs_free_block(path, block2) != 0)
        return 1;

    if (fs_read_superblock(path, &sb) != 0)
        return 1;

    printf("After freeing second block: %u\n", sb.free_blocks);

    printf("\nFree block counter test completed!\n");

    return 0;
}