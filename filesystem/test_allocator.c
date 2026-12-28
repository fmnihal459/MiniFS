#include <stdio.h>
#include <stdint.h>

#include "fs_bitmap.h"
#include "fs_format.h"

int main(void)
{
    const char *path = "storage/virtual_disk.img";

    uint32_t block1;
    uint32_t block2;

    printf("MiniFS Block Allocator Test\n");
    printf("---------------------------\n");

    if (fs_format_filesystem(path) != 0)
{
    printf("Filesystem formatting failed!\n");
    return 1;
}

    /* Allocate first block. */
    if (fs_allocate_block(path, &block1) != 0)
    {
        printf("First allocation failed!\n");
        return 1;
    }

    printf("First allocated block: %u\n", block1);

    /* Allocate second block. */
    if (fs_allocate_block(path, &block2) != 0)
    {
        printf("Second allocation failed!\n");
        return 1;
    }

    printf("Second allocated block: %u\n", block2);

    /* Check allocation status. */
    printf("Block %u used: %d\n",
           block1, fs_is_block_used(path, block1));

    /* Free first block. */
    if (fs_free_block(path, block1) != 0)
    {
        printf("Block freeing failed!\n");
        return 1;
    }

    printf("Block %u freed successfully!\n", block1);

    printf("Block %u used after freeing: %d\n",
           block1, fs_is_block_used(path, block1));

    /* Allocate again. */
    uint32_t block3;

    if (fs_allocate_block(path, &block3) != 0)
    {
        printf("Reallocation failed!\n");
        return 1;
    }

    printf("Reallocated block: %u\n", block3);

    return 0;
}