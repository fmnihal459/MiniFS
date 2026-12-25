#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#include "fs_bitmap.h"
#include "fs_file.h"
#include "fs_inode.h"
#include "fs_directory.h"
#include "fs_config.h"

int fs_create_file(const char *path,
                   uint32_t parent_inode,
                   const char *name,
                   uint32_t *inode_out)
{
    if (name == NULL || inode_out == NULL)
        return -1;

    uint32_t new_inode;

    /* Allocate an inode for the new file */
    if (fs_allocate_inode(path, FS_TYPE_FILE,
                          parent_inode, &new_inode) != 0)
        return -1;

    /* Register the filename in the parent directory */
    if (fs_add_directory_entry(path, parent_inode,
                               name, new_inode) != 0)
    {
        fs_free_inode(path, new_inode);
        return -1;
    }

    *inode_out = new_inode;

    return 0;
}

int fs_write_file(const char *path,
                  uint32_t inode_num,
                  const void *data,
                  size_t size)
{
    if (inode_num >= FS_INODE_COUNT ||
        (size > 0 && data == NULL) ||
        size > FS_DIRECT_POINTERS * FS_BLOCK_SIZE)
        return -1;

    FSInode inode;

    if (fs_read_inode(path, inode_num, &inode) != 0)
        return -1;

    if (inode.type != FS_TYPE_FILE)
        return -1;

    uint32_t new_blocks[FS_DIRECT_POINTERS] = {0};
    uint32_t allocated = 0;

    size_t remaining = size;
    const unsigned char *source = data;

    /* Allocate and write new data blocks */
    while (remaining > 0)
    {
        uint32_t block;

        if (fs_allocate_block(path, &block) != 0)
            goto cleanup;

        new_blocks[allocated++] = block;

        unsigned char buffer[FS_BLOCK_SIZE] = {0};

        size_t chunk = remaining < FS_BLOCK_SIZE
                       ? remaining : FS_BLOCK_SIZE;

        memcpy(buffer, source, chunk);

        FILE *disk = fopen(path, "r+b");

        if (disk == NULL)
            goto cleanup;

        long offset = (long)block * FS_BLOCK_SIZE;

        if (fseek(disk, offset, SEEK_SET) != 0 ||
            fwrite(buffer, sizeof(buffer), 1, disk) != 1)
        {
            fclose(disk);
            goto cleanup;
        }

        if (fclose(disk) != 0)
            goto cleanup;

        source += chunk;
        remaining -= chunk;
    }

    /* Save old block pointers */
    uint32_t old_blocks[FS_DIRECT_POINTERS];

    memcpy(old_blocks, inode.direct, sizeof(old_blocks));

    /* Update inode with new block pointers */
    memset(inode.direct, 0, sizeof(inode.direct));

    for (uint32_t i = 0; i < allocated; i++)
        inode.direct[i] = new_blocks[i];

    inode.size = size;
    inode.modified_at = (uint64_t)time(NULL);

    if (fs_write_inode(path, inode_num, &inode) != 0)
        goto cleanup;

    /* Release old data blocks */
    for (uint32_t i = 0; i < FS_DIRECT_POINTERS; i++)
    {
        if (old_blocks[i] != 0 &&
            fs_free_block(path, old_blocks[i]) != 0)
            return -1;
    }

    return 0;

cleanup:

    for (uint32_t i = 0; i < allocated; i++)
        fs_free_block(path, new_blocks[i]);

    return -1;
}

int fs_read_file(const char *path,
                 uint32_t inode_num,
                 void *buffer,
                 size_t buffer_size)
{
    if (inode_num >= FS_INODE_COUNT || buffer == NULL)
        return -1;

    FSInode inode;

    if (fs_read_inode(path, inode_num, &inode) != 0)
        return -1;

    if (inode.type != FS_TYPE_FILE)
        return -1;

    if (inode.size > buffer_size ||
        inode.size > FS_DIRECT_POINTERS * FS_BLOCK_SIZE)
        return -1;

    FILE *disk = fopen(path, "rb");

    if (disk == NULL)
        return -1;

    size_t remaining = inode.size;
    unsigned char *destination = buffer;

    for (uint32_t i = 0; remaining > 0; i++)
    {
        if (i >= FS_DIRECT_POINTERS || inode.direct[i] == 0)
        {
            fclose(disk);
            return -1;
        }

        size_t chunk = remaining < FS_BLOCK_SIZE
                       ? remaining : FS_BLOCK_SIZE;

        long offset = (long)inode.direct[i] * FS_BLOCK_SIZE;

        if (fseek(disk, offset, SEEK_SET) != 0 ||
            fread(destination, 1, chunk, disk) != chunk)
        {
            fclose(disk);
            return -1;
        }

        destination += chunk;
        remaining -= chunk;
    }

    if (fclose(disk) != 0)
        return -1;

    return 0;
}

int fs_delete_file(const char *path,
                   uint32_t parent_inode,
                   const char *name)
{
    if (name == NULL || name[0] == '\0')
        return -1;

    uint32_t inode_num;

    /* Find the file */
    if (fs_find_directory_entry(path, parent_inode,
                                name, &inode_num) != 0)
        return -1;

    FSInode inode;

    if (fs_read_inode(path, inode_num, &inode) != 0)
        return -1;

    /* Only regular files can be deleted here */
    if (inode.type != FS_TYPE_FILE)
        return -1;

    /* Release allocated data blocks */
    for (uint32_t i = 0; i < FS_DIRECT_POINTERS; i++)
    {
        if (inode.direct[i] != 0)
        {
            if (fs_free_block(path, inode.direct[i]) != 0)
                return -1;
        }
    }

    /* Remove the directory entry */
    if (fs_remove_directory_entry(path, parent_inode, name) != 0)
        return -1;

    /* Release the inode */
    if (fs_free_inode(path, inode_num) != 0)
        return -1;

    return 0;
}