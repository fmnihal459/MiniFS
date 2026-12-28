
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "fs_bitmap.h"
#include "fs_file.h"
#include "fs_inode.h"
#include "fs_directory.h"
#include "fs_config.h"

#define FS_POINTERS_PER_BLOCK (FS_BLOCK_SIZE / sizeof(uint32_t))

#define FS_SINGLE_CAPACITY FS_POINTERS_PER_BLOCK

#define FS_DOUBLE_CAPACITY \
    (FS_POINTERS_PER_BLOCK * FS_POINTERS_PER_BLOCK)

#define FS_MAX_FILE_BLOCKS \
    (FS_DIRECT_POINTERS + FS_SINGLE_CAPACITY + FS_DOUBLE_CAPACITY)

#define FS_MAX_FILE_SIZE \
    ((uint64_t)FS_MAX_FILE_BLOCKS * FS_BLOCK_SIZE)


/* Read a pointer block from disk. */
static int read_pointer_block(const char *path, uint32_t block,
                              uint32_t *pointers)
{
    FILE *disk = fopen(path, "rb");

    if (disk == NULL)
        return -1;

    long offset = (long)block * FS_BLOCK_SIZE;

    if (fseek(disk, offset, SEEK_SET) != 0 ||
        fread(pointers, FS_BLOCK_SIZE, 1, disk) != 1)
    {
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
        return -1;

    return 0;
}


/* Write a pointer block to disk. */
static int write_pointer_block(const char *path, uint32_t block,
                               const uint32_t *pointers)
{
    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
        return -1;

    long offset = (long)block * FS_BLOCK_SIZE;

    if (fseek(disk, offset, SEEK_SET) != 0 ||
        fwrite(pointers, FS_BLOCK_SIZE, 1, disk) != 1)
    {
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
        return -1;

    return 0;
}


/* Create a file and register it in its parent directory. */
int fs_create_file(const char *path, uint32_t parent_inode,
                   const char *name, uint32_t *inode_out)
{
    if (name == NULL || inode_out == NULL)
        return -1;

    uint32_t new_inode;

    if (fs_allocate_inode(path, FS_TYPE_FILE,
                          parent_inode, &new_inode) != 0)
        return -1;

    if (fs_add_directory_entry(path, parent_inode,
                               name, new_inode) != 0)
    {
        fs_free_inode(path, new_inode);
        return -1;
    }

    *inode_out = new_inode;

    return 0;
}


/*
 * Release all data and pointer blocks belonging to an inode.
 * The inode itself is not freed here.
 */
static int release_inode_blocks(const char *path, const FSInode *inode)
{
    uint32_t data_blocks =
        (uint32_t)((inode->size + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE);

    uint32_t single[FS_POINTERS_PER_BLOCK] = {0};
    uint32_t double_root[FS_POINTERS_PER_BLOCK] = {0};

    uint32_t double_count = 0;
    uint32_t double_leaves = 0;

    if (data_blocks > FS_DIRECT_POINTERS)
    {
        if (inode->single_indirect == 0 ||
            read_pointer_block(path, inode->single_indirect,
                               single) != 0)
            return -1;
    }

    if (data_blocks >
        FS_DIRECT_POINTERS + FS_SINGLE_CAPACITY)
    {
        if (inode->double_indirect == 0 ||
            read_pointer_block(path, inode->double_indirect,
                               double_root) != 0)
            return -1;

        double_count =
            data_blocks - FS_DIRECT_POINTERS - FS_SINGLE_CAPACITY;

        double_leaves =
            (double_count + FS_POINTERS_PER_BLOCK - 1) /
            FS_POINTERS_PER_BLOCK;
    }

    /* Release direct data blocks. */
    uint32_t direct_count =
        data_blocks < FS_DIRECT_POINTERS
            ? data_blocks
            : FS_DIRECT_POINTERS;

    for (uint32_t i = 0; i < direct_count; i++)
    {
        if (inode->direct[i] != 0 &&
            fs_free_block(path, inode->direct[i]) != 0)
            return -1;
    }

    /* Release single-indirect data blocks. */
    if (data_blocks > FS_DIRECT_POINTERS)
    {
        uint32_t count =
            data_blocks - FS_DIRECT_POINTERS;

        if (count > FS_SINGLE_CAPACITY)
            count = FS_SINGLE_CAPACITY;

        for (uint32_t i = 0; i < count; i++)
        {
            if (single[i] != 0 &&
                fs_free_block(path, single[i]) != 0)
                return -1;
        }

        if (fs_free_block(path, inode->single_indirect) != 0)
            return -1;
    }

    /* Release double-indirect data and secondary pointer blocks. */
    if (double_leaves > 0)
    {
        uint32_t remaining = double_count;

        for (uint32_t i = 0; i < double_leaves; i++)
        {
            uint32_t leaf[FS_POINTERS_PER_BLOCK] = {0};

            if (double_root[i] == 0 ||
                read_pointer_block(path, double_root[i],
                                   leaf) != 0)
                return -1;

            uint32_t count =
                remaining < FS_POINTERS_PER_BLOCK
                    ? remaining
                    : FS_POINTERS_PER_BLOCK;

            for (uint32_t j = 0; j < count; j++)
            {
                if (leaf[j] != 0 &&
                    fs_free_block(path, leaf[j]) != 0)
                    return -1;
            }

            if (fs_free_block(path, double_root[i]) != 0)
                return -1;

            remaining -= count;
        }

        if (fs_free_block(path, inode->double_indirect) != 0)
            return -1;
    }

    return 0;
}


/* Write or replace a file. */
int fs_write_file(const char *path, uint32_t inode_num,
                  const void *data, size_t size)
{
    if (inode_num >= FS_INODE_COUNT ||
        (size > 0 && data == NULL) ||
        (uint64_t)size > FS_MAX_FILE_SIZE)
        return -1;

    FSInode inode;

    if (fs_read_inode(path, inode_num, &inode) != 0)
        return -1;

    if (inode.type != FS_TYPE_FILE)
        return -1;

    uint32_t required =
        (uint32_t)((size + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE);

    /* Reject requests that cannot fit even before pointer overhead. */
    if (required > FS_DATA_BLOCK_COUNT)
        return -1;

    uint32_t *new_blocks =
        calloc(required > 0 ? required : 1, sizeof(uint32_t));

    if (new_blocks == NULL)
        return -1;

    uint32_t allocated = 0;
    uint32_t single_block = 0;
    uint32_t double_root_block = 0;

    uint32_t *double_leaves = NULL;
    uint32_t double_leaf_count = 0;

    size_t remaining = size;
    const unsigned char *source = data;

    /* Allocate and write all data blocks. */
    while (remaining > 0)
    {
        uint32_t block;

        if (fs_allocate_block(path, &block) != 0)
            goto cleanup;

        new_blocks[allocated++] = block;

        unsigned char buffer[FS_BLOCK_SIZE] = {0};

        size_t chunk =
            remaining < FS_BLOCK_SIZE
                ? remaining
                : FS_BLOCK_SIZE;

        memcpy(buffer, source, chunk);

        FILE *disk = fopen(path, "r+b");

        if (disk == NULL)
            goto cleanup;

        long offset = (long)block * FS_BLOCK_SIZE;

        if (fseek(disk, offset, SEEK_SET) != 0 ||
            fwrite(buffer, FS_BLOCK_SIZE, 1, disk) != 1)
        {
            fclose(disk);
            goto cleanup;
        }

        if (fclose(disk) != 0)
            goto cleanup;

        source += chunk;
        remaining -= chunk;
    }

    /* Build single-indirect addressing. */
    if (allocated > FS_DIRECT_POINTERS)
    {
        if (fs_allocate_block(path, &single_block) != 0)
            goto cleanup;

        uint32_t single[FS_POINTERS_PER_BLOCK] = {0};

        uint32_t count = allocated - FS_DIRECT_POINTERS;

        if (count > FS_SINGLE_CAPACITY)
            count = FS_SINGLE_CAPACITY;

        for (uint32_t i = 0; i < count; i++)
            single[i] = new_blocks[FS_DIRECT_POINTERS + i];

        if (write_pointer_block(path, single_block, single) != 0)
            goto cleanup;
    }

    /* Build double-indirect addressing. */
    if (allocated >
        FS_DIRECT_POINTERS + FS_SINGLE_CAPACITY)
    {
        uint32_t double_data_count =
            allocated - FS_DIRECT_POINTERS - FS_SINGLE_CAPACITY;

        double_leaf_count =
            (double_data_count + FS_POINTERS_PER_BLOCK - 1) /
            FS_POINTERS_PER_BLOCK;

        double_leaves =
            calloc(double_leaf_count, sizeof(uint32_t));

        if (double_leaves == NULL)
            goto cleanup;

        uint32_t double_root[FS_POINTERS_PER_BLOCK] = {0};

        uint32_t position =
            FS_DIRECT_POINTERS + FS_SINGLE_CAPACITY;

        uint32_t remaining_double = double_data_count;

        for (uint32_t i = 0; i < double_leaf_count; i++)
        {
            uint32_t leaf_block;

            if (fs_allocate_block(path, &leaf_block) != 0)
                goto cleanup;

            double_leaves[i] = leaf_block;
            double_root[i] = leaf_block;

            uint32_t leaf[FS_POINTERS_PER_BLOCK] = {0};

            uint32_t count =
                remaining_double < FS_POINTERS_PER_BLOCK
                    ? remaining_double
                    : FS_POINTERS_PER_BLOCK;

            for (uint32_t j = 0; j < count; j++)
                leaf[j] = new_blocks[position++];

            if (write_pointer_block(path, leaf_block, leaf) != 0)
                goto cleanup;

            remaining_double -= count;
        }

        if (fs_allocate_block(path, &double_root_block) != 0)
            goto cleanup;

        if (write_pointer_block(path, double_root_block,
                                double_root) != 0)
            goto cleanup;
    }

    /*
     * Save the old inode.
     * The old blocks are released only after the new inode
     * has been successfully written.
     */
    FSInode old_inode = inode;

    memset(inode.direct, 0, sizeof(inode.direct));

    for (uint32_t i = 0;
         i < allocated && i < FS_DIRECT_POINTERS; i++)
    {
        inode.direct[i] = new_blocks[i];
    }

    inode.single_indirect = single_block;
    inode.double_indirect = double_root_block;
    inode.size = size;
    inode.modified_at = (uint64_t)time(NULL);

    if (fs_write_inode(path, inode_num, &inode) != 0)
        goto cleanup;

    /* New inode is committed. Release the old file storage. */
    if (release_inode_blocks(path, &old_inode) != 0)
    {
        free(new_blocks);
        free(double_leaves);
        return -1;
    }

    free(new_blocks);
    free(double_leaves);

    return 0;

cleanup:

    /* Release newly allocated data blocks. */
    for (uint32_t i = 0; i < allocated; i++)
    {
        if (new_blocks[i] != 0)
            fs_free_block(path, new_blocks[i]);
    }

    /* Release newly allocated pointer blocks. */
    if (single_block != 0)
        fs_free_block(path, single_block);

    if (double_leaves != NULL)
    {
        for (uint32_t i = 0; i < double_leaf_count; i++)
        {
            if (double_leaves[i] != 0)
                fs_free_block(path, double_leaves[i]);
        }
    }

    if (double_root_block != 0)
        fs_free_block(path, double_root_block);

    free(new_blocks);
    free(double_leaves);

    return -1;
}


/* Read a file using direct, single-indirect, and double-indirect pointers. */
int fs_read_file(const char *path, uint32_t inode_num,
                 void *buffer, size_t buffer_size)
{
    if (inode_num >= FS_INODE_COUNT || buffer == NULL)
        return -1;

    FSInode inode;

    if (fs_read_inode(path, inode_num, &inode) != 0)
        return -1;

    if (inode.type != FS_TYPE_FILE)
        return -1;

    if (inode.size > buffer_size ||
        inode.size > FS_MAX_FILE_SIZE)
        return -1;

    if (inode.size == 0)
        return 0;

    uint32_t data_blocks =
        (uint32_t)((inode.size + FS_BLOCK_SIZE - 1) /
                   FS_BLOCK_SIZE);

    uint32_t single[FS_POINTERS_PER_BLOCK] = {0};
    uint32_t double_root[FS_POINTERS_PER_BLOCK] = {0};

    if (data_blocks > FS_DIRECT_POINTERS)
    {
        if (inode.single_indirect == 0 ||
            read_pointer_block(path, inode.single_indirect,
                               single) != 0)
            return -1;
    }

    if (data_blocks >
        FS_DIRECT_POINTERS + FS_SINGLE_CAPACITY)
    {
        if (inode.double_indirect == 0 ||
            read_pointer_block(path, inode.double_indirect,
                               double_root) != 0)
            return -1;
    }

    FILE *disk = fopen(path, "rb");

    if (disk == NULL)
        return -1;

    unsigned char *destination = buffer;
    size_t remaining = (size_t)inode.size;

    uint32_t cached_leaf_index = UINT32_MAX;
    uint32_t double_leaf[FS_POINTERS_PER_BLOCK] = {0};

    for (uint32_t i = 0; i < data_blocks; i++)
    {
        uint32_t block;

        if (i < FS_DIRECT_POINTERS)
        {
            block = inode.direct[i];
        }
        else if (i < FS_DIRECT_POINTERS + FS_SINGLE_CAPACITY)
        {
            block = single[i - FS_DIRECT_POINTERS];
        }
        else
        {
            uint32_t double_index =
                i - FS_DIRECT_POINTERS - FS_SINGLE_CAPACITY;

            uint32_t leaf_index =
                double_index / FS_POINTERS_PER_BLOCK;

            uint32_t entry_index =
                double_index % FS_POINTERS_PER_BLOCK;

            if (leaf_index != cached_leaf_index)
            {
                if (double_root[leaf_index] == 0)
                {
                    fclose(disk);
                    return -1;
                }

                long leaf_offset =
                    (long)double_root[leaf_index] * FS_BLOCK_SIZE;

                if (fseek(disk, leaf_offset, SEEK_SET) != 0 ||
                    fread(double_leaf, FS_BLOCK_SIZE, 1, disk) != 1)
                {
                    fclose(disk);
                    return -1;
                }

                cached_leaf_index = leaf_index;
            }

            block = double_leaf[entry_index];
        }

        if (block == 0)
        {
            fclose(disk);
            return -1;
        }

        size_t chunk =
            remaining < FS_BLOCK_SIZE
                ? remaining
                : FS_BLOCK_SIZE;

        long offset = (long)block * FS_BLOCK_SIZE;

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


/* Delete a file and release its data and pointer blocks. */
int fs_delete_file(const char *path, uint32_t parent_inode,
                   const char *name)
{
    if (name == NULL || name[0] == '\0')
        return -1;

    uint32_t inode_num;

    if (fs_find_directory_entry(path, parent_inode,
                                name, &inode_num) != 0)
        return -1;

    FSInode inode;

    if (fs_read_inode(path, inode_num, &inode) != 0)
        return -1;

    if (inode.type != FS_TYPE_FILE)
        return -1;

    FSInode old_inode = inode;

    /* Clear all addressing information from the inode. */
    memset(inode.direct, 0, sizeof(inode.direct));

    inode.single_indirect = 0;
    inode.double_indirect = 0;
    inode.size = 0;
    inode.modified_at = (uint64_t)time(NULL);

    if (fs_write_inode(path, inode_num, &inode) != 0)
        return -1;

    if (release_inode_blocks(path, &old_inode) != 0)
        return -1;

    if (fs_remove_directory_entry(path, parent_inode, name) != 0)
        return -1;

    if (fs_free_inode(path, inode_num) != 0)
        return -1;

    return 0;
}
