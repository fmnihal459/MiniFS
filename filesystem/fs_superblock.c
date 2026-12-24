#include "fs_superblock.h"

#include <stdio.h>
#include <string.h>

int fs_write_superblock(const char *path)
{
    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
    {
        perror("Failed to open virtual disk");
        return -1;
    }

    FSSuperblock sb = {0};

    memcpy(sb.magic, FS_MAGIC, sizeof(sb.magic));

    sb.version = FS_VERSION;
    sb.block_size = FS_BLOCK_SIZE;
    sb.total_blocks = FS_TOTAL_BLOCKS;
    sb.disk_size = FS_DISK_SIZE;

    sb.free_blocks = FS_DATA_BLOCK_COUNT;
    sb.inode_count = FS_INODE_COUNT;
    sb.free_inodes = FS_INODE_COUNT - 1;

    sb.bitmap_start = FS_BITMAP_BLOCK;
    sb.bitmap_blocks = 1;

    sb.inode_table_start = FS_INODE_TABLE_START;
    sb.inode_table_blocks = FS_INODE_TABLE_BLOCKS;

    sb.data_start = FS_DATA_START_BLOCK;
    sb.data_block_count = FS_DATA_BLOCK_COUNT;

    sb.root_inode = FS_ROOT_INODE;
    sb.clean = 1;

    if (fseek(disk, 0, SEEK_SET) != 0)
    {
        perror("Failed to seek to superblock");
        fclose(disk);
        return -1;
    }

    if (fwrite(&sb, sizeof(sb), 1, disk) != 1)
    {
        perror("Failed to write superblock");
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

int fs_read_superblock(const char *path, FSSuperblock *sb)
{
    FILE *disk = fopen(path, "rb");

    if (disk == NULL)
    {
        perror("Failed to open virtual disk");
        return -1;
    }

    if (fread(sb, sizeof(*sb), 1, disk) != 1)
    {
        perror("Failed to read superblock");
        fclose(disk);
        return -1;
    }

    fclose(disk);

    if (memcmp(sb->magic, FS_MAGIC, sizeof(sb->magic)) != 0)
    {
        printf("Invalid filesystem magic!\n");
        return -1;
    }

    if (sb->version != FS_VERSION)
    {
        printf("Unsupported filesystem version!\n");
        return -1;
    }

    return 0;
}

int fs_update_free_blocks(const char *path, int change)
{
    if (change != -1 && change != 1)
        return -1;

    FSSuperblock sb;

    if (fs_read_superblock(path, &sb) != 0)
        return -1;

    if (change == -1 && sb.free_blocks == 0)
        return -1;

    if (change == 1 && sb.free_blocks >= sb.data_block_count)
        return -1;

    if (change == -1)
        sb.free_blocks--;
    else
        sb.free_blocks++;

    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
    {
        perror("Failed to open virtual disk");
        return -1;
    }

    if (fseek(disk, 0, SEEK_SET) != 0)
    {
        fclose(disk);
        return -1;
    }

    if (fwrite(&sb, sizeof(sb), 1, disk) != 1)
    {
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
        return -1;

    return 0;
}