#include <stdio.h>
#include <string.h>
#include <time.h>

#include "fs_inode.h"
#include "fs_config.h"
#include "fs_superblock.h"
#include "fs_directory.h"

int fs_initialize_inode_table(const char *path)
{
    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
    {
        perror("Failed to open virtual disk");
        return -1;
    }

    FSInode empty_inode = {0};

    if (fseek(disk, FS_INODE_TABLE_START * FS_BLOCK_SIZE, SEEK_SET) != 0)
    {
        fclose(disk);
        return -1;
    }

    for (uint32_t i = 0; i < FS_INODE_COUNT; i++)
    {
        if (fwrite(&empty_inode, sizeof(FSInode), 1, disk) != 1)
        {
            fclose(disk);
            return -1;
        }
    }

    FSInode root_inode = {0};

    root_inode.type = FS_TYPE_DIRECTORY;
    root_inode.permissions = 0755;
    root_inode.parent_inode = FS_ROOT_INODE;

    if (fseek(disk, (FS_INODE_TABLE_START * FS_BLOCK_SIZE) + (FS_ROOT_INODE * FS_INODE_SIZE),
              SEEK_SET) != 0)
    {
        fclose(disk);
        return -1;
    }

    if (fwrite(&root_inode, sizeof(FSInode), 1, disk) != 1)
    {
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
        return -1;

    return 0;
}

int fs_read_inode(const char *path, uint32_t inode_num, FSInode *inode_out)
{
    if (inode_num >= FS_INODE_COUNT || inode_out == NULL)
        return -1;

    FILE *disk = fopen(path, "rb");

    if (disk == NULL)
    {
        perror("Failed to open virtual disk");
        return -1;
    }

    long offset = (FS_INODE_TABLE_START * FS_BLOCK_SIZE) + (inode_num * FS_INODE_SIZE);

    if (fseek(disk, offset, SEEK_SET) != 0)
    {
        fclose(disk);
        return -1;
    }

    if (fread(inode_out, sizeof(FSInode), 1, disk) != 1)
    {
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
        return -1;

    return 0;
}

int fs_write_inode(const char *path, uint32_t inode_num, const FSInode *inode)
{
    if (inode_num >= FS_INODE_COUNT || inode == NULL)
        return -1;

    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
    {
        perror("Failed to open virtual disk");
        return -1;
    }

    long offset = (FS_INODE_TABLE_START * FS_BLOCK_SIZE) + (inode_num * FS_INODE_SIZE);

    if (fseek(disk, offset, SEEK_SET) != 0)
    {
        fclose(disk);
        return -1;
    }

    if (fwrite(inode, sizeof(FSInode), 1, disk) != 1)
    {
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
        return -1;

    return 0;
}

static int fs_update_free_inodes(const char *path, int change)
{
    if (change != -1 && change != 1)
        return -1;

    FSSuperblock sb;

    if (fs_read_superblock(path, &sb) != 0)
        return -1;

    if (change == -1 && sb.free_inodes == 0)
        return -1;

    if (change == 1 && sb.free_inodes >= sb.inode_count - 1)
        return -1;

    if (change == -1)
        sb.free_inodes--;
    else
        sb.free_inodes++;

    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
        return -1;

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

int fs_allocate_inode(const char *path, uint8_t type, uint32_t parent_inode, uint32_t *inode_out)
{
    if ((type != FS_TYPE_FILE && type != FS_TYPE_DIRECTORY) || parent_inode >= FS_INODE_COUNT ||
        inode_out == NULL)
        return -1;

    FSInode parent;

    if (fs_read_inode(path, parent_inode, &parent) != 0 || parent.type != FS_TYPE_DIRECTORY)
        return -1;

    for (uint32_t i = 1; i < FS_INODE_COUNT; i++)
    {
        FSInode inode;

        if (fs_read_inode(path, i, &inode) != 0)
            return -1;

        if (inode.type == FS_TYPE_FREE)
        {
            FSInode new_inode = {0};

            new_inode.type = type;
            new_inode.permissions = (type == FS_TYPE_DIRECTORY) ? 0755 : 0644;
            new_inode.parent_inode = parent_inode;
            new_inode.created_at = (uint64_t)time(NULL);
            new_inode.modified_at = new_inode.created_at;

            /* Reserve an inode in the superblock counter */
            if (fs_update_free_inodes(path, -1) != 0)
                return -1;

            /* Write the new inode */
            if (fs_write_inode(path, i, &new_inode) != 0)
            {
                /* Roll back the counter */
                fs_update_free_inodes(path, 1);
                return -1;
            }
            *inode_out = i;
            return 0;
        }
    }

    return -1;
}

int fs_free_inode(const char *path, uint32_t inode_num)
{
    if (path == NULL || inode_num == FS_ROOT_INODE || inode_num >= FS_INODE_COUNT)
        return -1;

    FSInode inode;

    if (fs_read_inode(path, inode_num, &inode) != 0)
        return -1;

    if (inode.type == FS_TYPE_FREE)
        return -1;

    /* Directories must be empty before deletion */
    if (inode.type == FS_TYPE_DIRECTORY)
    {
        int empty = fs_is_directory_empty(path, inode_num);

        if (empty != 1)
            return -1;
    }

    /* Validate the parent inode */
    if (inode.parent_inode >= FS_INODE_COUNT)
        return -1;

    /* Do not free an inode while a directory still references it */
    int referenced = fs_is_inode_referenced(path, inode.parent_inode, inode_num);

    if (referenced != 0)
        return -1;

    /* Reject inodes that still reference disk blocks */
    for (uint32_t i = 0; i < FS_DIRECT_POINTERS; i++)
    {
        if (inode.direct[i] != 0)
            return -1;
    }

    if (inode.single_indirect != 0 || inode.double_indirect != 0)
        return -1;

    /* Reserve the free inode count */
    if (fs_update_free_inodes(path, 1) != 0)
        return -1;

    /* Clear the inode */
    FSInode empty_inode = {0};

    if (fs_write_inode(path, inode_num, &empty_inode) != 0)
    {
        /* Roll back the counter */
        fs_update_free_inodes(path, -1);
        return -1;
    }

    return 0;
}