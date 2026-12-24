#include "fs_bitmap.h"
#include "fs_config.h"
#include "fs_superblock.h"

#include <stdio.h>
#include <stdint.h>

int fs_initialize_bitmap(const char *path)
{
    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
    {
        perror("Failed to open virtual disk");
        return -1;
    }

    uint8_t bitmap[FS_BLOCK_SIZE] = {0};

    /* Mark filesystem metadata blocks as occupied. */
    for (uint32_t i = 0; i < FS_DATA_START_BLOCK; i++)
    {
        bitmap[i / 8] |= (1u << (i % 8));
    }

    /* Move to the bitmap block. */
    if (fseek(disk, FS_BITMAP_BLOCK * FS_BLOCK_SIZE, SEEK_SET) != 0)
    {
        perror("Failed to seek to bitmap");
        fclose(disk);
        return -1;
    }

    /* Write the entire bitmap block. */
    if (fwrite(bitmap, 1, sizeof(bitmap), disk) != sizeof(bitmap))
    {
        perror("Failed to write bitmap");
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
    {
        perror("Failed to close virtual disk");
        return -1;
    }

    return 0;
}

int fs_read_bitmap(const char *path, uint8_t *bitmap)
{
    FILE *disk = fopen(path, "rb");

    if (disk == NULL)
    {
        perror("Failed to open virtual disk");
        return -1;
    }

    if (fseek(disk, FS_BITMAP_BLOCK * FS_BLOCK_SIZE, SEEK_SET) != 0)
    {
        perror("Failed to seek to bitmap");
        fclose(disk);
        return -1;
    }

    if (fread(bitmap, 1, FS_BLOCK_SIZE, disk) != FS_BLOCK_SIZE)
    {
        perror("Failed to read bitmap");
        fclose(disk);
        return -1;
    }

    fclose(disk);
    return 0;
}

/* Allocate the first available data block. */
int fs_allocate_block(const char *path, uint32_t *block_out)
{
    if (block_out == NULL)
        return -1;

    uint8_t bitmap[FS_BLOCK_SIZE];

    if (fs_read_bitmap(path, bitmap) != 0)
        return -1;

    for (uint32_t i = FS_DATA_START_BLOCK; i < FS_TOTAL_BLOCKS; i++)
    {
        uint32_t byte_index = i / 8;
        uint32_t bit_position = i % 8;

        int used = (bitmap[byte_index] >> bit_position) & 1;

        if (!used)
        {
            bitmap[byte_index] |= (1u << bit_position);

            FILE *disk = fopen(path, "r+b");

            if (disk == NULL)
                return -1;

            if (fseek(disk, FS_BITMAP_BLOCK * FS_BLOCK_SIZE, SEEK_SET) != 0)
            {
                fclose(disk);
                return -1;
            }

            if (fwrite(bitmap, 1, FS_BLOCK_SIZE, disk) != FS_BLOCK_SIZE)
            {
                fclose(disk);
                return -1;
            }

            if (fclose(disk) != 0)
                return -1;
            
            if (fs_update_free_blocks(path, -1) != 0)
                return -1;
            
            *block_out = i;
            return 0;
        }
    }

    return -1;
}


/* Free an allocated data block. */
int fs_free_block(const char *path, uint32_t block)
{
    if (block < FS_DATA_START_BLOCK || block >= FS_TOTAL_BLOCKS)
        return -1;

    uint8_t bitmap[FS_BLOCK_SIZE];

    if (fs_read_bitmap(path, bitmap) != 0)
        return -1;

    uint32_t byte_index = block / 8;
    uint32_t bit_position = block % 8;

    int used = (bitmap[byte_index] >> bit_position) & 1;

    if (!used)
        return -1;

    bitmap[byte_index] &= ~(1u << bit_position);

    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
        return -1;

    if (fseek(disk, FS_BITMAP_BLOCK * FS_BLOCK_SIZE, SEEK_SET) != 0)
    {
        fclose(disk);
        return -1;
    }

    if (fwrite(bitmap, 1, FS_BLOCK_SIZE, disk) != FS_BLOCK_SIZE)
    {
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
        return -1;

    if (fs_update_free_blocks(path, 1) != 0)
        return -1;

    return 0;
}


/* Check whether a block is occupied. */
int fs_is_block_used(const char *path, uint32_t block)
{
    if (block >= FS_TOTAL_BLOCKS)
        return -1;

    uint8_t bitmap[FS_BLOCK_SIZE];

    if (fs_read_bitmap(path, bitmap) != 0)
        return -1;

    uint32_t byte_index = block / 8;
    uint32_t bit_position = block % 8;

    return (bitmap[byte_index] >> bit_position) & 1;
}