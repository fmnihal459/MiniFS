#include "fs_disk.h"
#include "fs_config.h"

#include <stdio.h>
#include <stdint.h>

int fs_create_disk(const char *path)
{
    FILE *disk = fopen(path, "wb");

    if (disk == NULL)
    {
        perror("Failed to create virtual disk");
        return -1;
    }

    uint8_t zero_block[FS_BLOCK_SIZE] = {0};

    for (int i = 0; i < FS_TOTAL_BLOCKS; i++)
    {
        if (fwrite(zero_block, 1, FS_BLOCK_SIZE, disk) != FS_BLOCK_SIZE)
        {
            perror("Failed to write virtual disk");
            fclose(disk);
            return -1;
        }
    }

    if (fclose(disk) != 0)
    {
        perror("Failed to close virtual disk");
        return -1;
    }

    return 0;
}