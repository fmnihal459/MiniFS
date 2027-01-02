#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include <time.h>

#include "fs_directory.h"
#include "fs_inode.h"
#include "fs_bitmap.h"
#include "fs_config.h"

#define FS_ENTRIES_PER_BLOCK (FS_BLOCK_SIZE / sizeof(FSDirectoryEntry))

static int fs_initialize_directory_block(const char *path, uint32_t block_num)
{
    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
        return -1;

    FSDirectoryEntry entries[FS_ENTRIES_PER_BLOCK];

    for (uint32_t i = 0; i < FS_ENTRIES_PER_BLOCK; i++)
    {
        entries[i].inode_num = UINT32_MAX;
        memset(entries[i].name, 0, sizeof(entries[i].name));
    }

    long offset = (long)block_num * FS_BLOCK_SIZE;

    if (fseek(disk, offset, SEEK_SET) != 0)
    {
        fclose(disk);
        return -1;
    }

    if (fwrite(entries, sizeof(entries), 1, disk) != 1)
    {
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
        return -1;

    return 0;
}

int fs_add_directory_entry(const char *path, uint32_t parent_inode, const char *name,
                           uint32_t child_inode)
{
    if (name == NULL || name[0] == '\0' || strlen(name) > FS_MAX_FILENAME ||
        strchr(name, '/') != NULL || parent_inode >= FS_INODE_COUNT ||
        child_inode >= FS_INODE_COUNT)
        return -1;

    FSInode parent, child;

    if (fs_read_inode(path, parent_inode, &parent) != 0 ||
        fs_read_inode(path, child_inode, &child) != 0)
        return -1;

    if (parent.type != FS_TYPE_DIRECTORY || child.type == FS_TYPE_FREE ||
        child.parent_inode != parent_inode || child_inode == parent_inode)
        return -1;

    uint32_t total_slots = parent.size / sizeof(FSDirectoryEntry);
    uint32_t slot = total_slots;

    /* Search existing entries */
    for (uint32_t i = 0; i < total_slots; i++)
    {
        uint32_t block_index = i / FS_ENTRIES_PER_BLOCK;
        uint32_t entry_index = i % FS_ENTRIES_PER_BLOCK;

        if (block_index >= FS_DIRECT_POINTERS)
            return -1;

        FSDirectoryEntry entry;

        long offset = (long)parent.direct[block_index] * FS_BLOCK_SIZE +
                      entry_index * sizeof(FSDirectoryEntry);

        FILE *disk = fopen(path, "rb");

        if (disk == NULL)
            return -1;

        if (parent.direct[block_index] == 0 || fseek(disk, offset, SEEK_SET) != 0 ||
            fread(&entry, sizeof(entry), 1, disk) != 1)
        {
            fclose(disk);
            return -1;
        }

        fclose(disk);

        if (entry.inode_num != UINT32_MAX && strcmp(entry.name, name) == 0)
            return -1;

        if (entry.inode_num == UINT32_MAX && slot == total_slots)
            slot = i;
    }

    uint32_t block_index = slot / FS_ENTRIES_PER_BLOCK;
    uint32_t entry_index = slot % FS_ENTRIES_PER_BLOCK;

    if (block_index >= FS_DIRECT_POINTERS)
        return -1;

    /* Allocate a new block if needed */
    if (parent.direct[block_index] == 0)
    {
        uint32_t new_block;

        if (fs_allocate_block(path, &new_block) != 0)
            return -1;

        if (fs_initialize_directory_block(path, new_block) != 0)
        {
            fs_free_block(path, new_block);
            return -1;
        }

        parent.direct[block_index] = new_block;
    }

    /* Prepare directory entry */
    FSDirectoryEntry new_entry = {0};

    new_entry.inode_num = child_inode;
    strcpy(new_entry.name, name);

    long offset =
        (long)parent.direct[block_index] * FS_BLOCK_SIZE + entry_index * sizeof(FSDirectoryEntry);

    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
        return -1;

    if (fseek(disk, offset, SEEK_SET) != 0 || fwrite(&new_entry, sizeof(new_entry), 1, disk) != 1)
    {
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
        return -1;

    if (slot == total_slots)
        parent.size += sizeof(FSDirectoryEntry);

    parent.modified_at = (uint64_t)time(NULL);

    if (fs_write_inode(path, parent_inode, &parent) != 0)
        return -1;

    return 0;
}

int fs_find_directory_entry(const char *path, uint32_t parent_inode, const char *name,
                            uint32_t *inode_out)
{
    if (name == NULL || name[0] == '\0' || parent_inode >= FS_INODE_COUNT || inode_out == NULL)
        return -1;

    FSInode parent;

    if (fs_read_inode(path, parent_inode, &parent) != 0)
        return -1;

    if (parent.type != FS_TYPE_DIRECTORY)
        return -1;

    uint32_t total_slots = parent.size / sizeof(FSDirectoryEntry);

    FILE *disk = fopen(path, "rb");

    if (disk == NULL)
        return -1;

    for (uint32_t i = 0; i < total_slots; i++)
    {
        uint32_t block_index = i / FS_ENTRIES_PER_BLOCK;
        uint32_t entry_index = i % FS_ENTRIES_PER_BLOCK;

        if (block_index >= FS_DIRECT_POINTERS || parent.direct[block_index] == 0)
        {
            fclose(disk);
            return -1;
        }

        FSDirectoryEntry entry;

        long offset = (long)parent.direct[block_index] * FS_BLOCK_SIZE +
                      entry_index * sizeof(FSDirectoryEntry);

        if (fseek(disk, offset, SEEK_SET) != 0 || fread(&entry, sizeof(entry), 1, disk) != 1)
        {
            fclose(disk);
            return -1;
        }

        if (entry.inode_num != UINT32_MAX && strcmp(entry.name, name) == 0)
        {
            *inode_out = entry.inode_num;
            fclose(disk);
            return 0;
        }
    }

    fclose(disk);
    return -1;
}


int fs_rename_directory_entry(const char *path, uint32_t parent_inode,
                              const char *old_name, const char *new_name)
{
    if (path == NULL || old_name == NULL || new_name == NULL ||
        old_name[0] == '\0' || new_name[0] == '\0' ||
        strlen(old_name) > FS_MAX_FILENAME ||
        strlen(new_name) > FS_MAX_FILENAME ||
        strchr(old_name, '/') != NULL ||
        strchr(new_name, '/') != NULL ||
        parent_inode >= FS_INODE_COUNT)
        return -1;

    FSInode parent;

    if (fs_read_inode(path, parent_inode, &parent) != 0)
        return -1;

    if (parent.type != FS_TYPE_DIRECTORY ||
        parent.size % sizeof(FSDirectoryEntry) != 0)
        return -1;

    uint32_t total_slots = parent.size / sizeof(FSDirectoryEntry);

    if (total_slots > FS_DIRECT_POINTERS * FS_ENTRIES_PER_BLOCK)
        return -1;

    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
        return -1;

    long target_offset = -1;
    FSDirectoryEntry target_entry = {0};
    int found_old = 0;
    int duplicate = 0;

    for (uint32_t i = 0; i < total_slots; i++)
    {
        uint32_t block_index = i / FS_ENTRIES_PER_BLOCK;
        uint32_t entry_index = i % FS_ENTRIES_PER_BLOCK;

        uint32_t block_num = parent.direct[block_index];

        if (block_num < FS_DATA_START_BLOCK ||
            block_num >= FS_TOTAL_BLOCKS)
        {
            fclose(disk);
            return -1;
        }

        long offset = (long)block_num * FS_BLOCK_SIZE +
                      (long)entry_index * sizeof(FSDirectoryEntry);

        FSDirectoryEntry entry;

        if (fseek(disk, offset, SEEK_SET) != 0 ||
            fread(&entry, sizeof(entry), 1, disk) != 1)
        {
            fclose(disk);
            return -1;
        }

        if (entry.inode_num == UINT32_MAX)
            continue;

        if (entry.inode_num >= FS_INODE_COUNT ||
            memchr(entry.name, '\0', sizeof(entry.name)) == NULL)
        {
            fclose(disk);
            return -1;
        }

        if (strcmp(entry.name, old_name) == 0)
        {
            target_offset = offset;
            target_entry = entry;
            found_old = 1;
            continue;
        }

        if (strcmp(entry.name, new_name) == 0)
            duplicate = 1;
    }

    if (fclose(disk) != 0)
        return -1;

    if (!found_old || duplicate)
        return -1;

    memset(target_entry.name, 0, sizeof(target_entry.name));
    strcpy(target_entry.name, new_name);

    disk = fopen(path, "r+b");

    if (disk == NULL)
        return -1;

    if (fseek(disk, target_offset, SEEK_SET) != 0 ||
        fwrite(&target_entry, sizeof(target_entry), 1, disk) != 1)
    {
        fclose(disk);
        return -1;
    }

    if (fclose(disk) != 0)
        return -1;

    parent.modified_at = (uint64_t)time(NULL);

    return fs_write_inode(path, parent_inode, &parent);
}

int fs_remove_directory_entry(const char *path, uint32_t parent_inode, const char *name)
{
    if (name == NULL || name[0] == '\0' || parent_inode >= FS_INODE_COUNT)
        return -1;

    FSInode parent;

    if (fs_read_inode(path, parent_inode, &parent) != 0)
        return -1;

    if (parent.type != FS_TYPE_DIRECTORY)
        return -1;

    uint32_t total_slots = parent.size / sizeof(FSDirectoryEntry);

    FILE *disk = fopen(path, "r+b");

    if (disk == NULL)
        return -1;

    for (uint32_t i = 0; i < total_slots; i++)
    {
        uint32_t block_index = i / FS_ENTRIES_PER_BLOCK;
        uint32_t entry_index = i % FS_ENTRIES_PER_BLOCK;

        if (block_index >= FS_DIRECT_POINTERS || parent.direct[block_index] == 0)
        {
            fclose(disk);
            return -1;
        }

        FSDirectoryEntry entry;

        long offset = (long)parent.direct[block_index] * FS_BLOCK_SIZE +
                      entry_index * sizeof(FSDirectoryEntry);

        if (fseek(disk, offset, SEEK_SET) != 0 || fread(&entry, sizeof(entry), 1, disk) != 1)
        {
            fclose(disk);
            return -1;
        }

        if (entry.inode_num != UINT32_MAX && strcmp(entry.name, name) == 0)
        {
            entry.inode_num = UINT32_MAX;
            memset(entry.name, 0, sizeof(entry.name));

            if (fseek(disk, offset, SEEK_SET) != 0 || fwrite(&entry, sizeof(entry), 1, disk) != 1)
            {
                fclose(disk);
                return -1;
            }

            if (fclose(disk) != 0)
                return -1;

            parent.modified_at = (uint64_t)time(NULL);

            return fs_write_inode(path, parent_inode, &parent);
        }
    }

    fclose(disk);
    return -1;
}

int fs_is_directory_empty(const char *path, uint32_t inode_num)
{
    if (path == NULL || inode_num >= FS_INODE_COUNT)
        return -1;

    FSInode dir;

    if (fs_read_inode(path, inode_num, &dir) != 0)
        return -1;

    if (dir.type != FS_TYPE_DIRECTORY)
        return -1;

    if (dir.size % sizeof(FSDirectoryEntry) != 0)
        return -1;

    uint32_t total_slots = dir.size / sizeof(FSDirectoryEntry);

    if (total_slots > FS_DIRECT_POINTERS * FS_ENTRIES_PER_BLOCK)
        return -1;

    FILE *disk = fopen(path, "rb");

    if (disk == NULL)
        return -1;

    for (uint32_t i = 0; i < total_slots; i++)
    {
        uint32_t block_index = i / FS_ENTRIES_PER_BLOCK;
        uint32_t entry_index = i % FS_ENTRIES_PER_BLOCK;

        uint32_t block_num = dir.direct[block_index];

        if (block_num < FS_DATA_START_BLOCK || block_num >= FS_TOTAL_BLOCKS)
        {
            fclose(disk);
            return -1;
        }

        FSDirectoryEntry entry;

        long offset =
            (long)block_num * FS_BLOCK_SIZE + (long)entry_index * sizeof(FSDirectoryEntry);

        if (fseek(disk, offset, SEEK_SET) != 0 ||
            fread(&entry, sizeof(FSDirectoryEntry), 1, disk) != 1)
        {
            fclose(disk);
            return -1;
        }

        if (entry.inode_num != UINT32_MAX)
        {
            fclose(disk);
            return 0;
        }
    }

    if (fclose(disk) != 0)
        return -1;

    return 1;
}


int fs_list_directory(const char *path, uint32_t inode_num,
                      FSDirectoryEntry *entries, uint32_t capacity,
                      uint32_t *count_out)
{
    if (path == NULL || entries == NULL || count_out == NULL ||
        inode_num >= FS_INODE_COUNT)
        return -1;

    *count_out = 0;

    FSInode dir;

    if (fs_read_inode(path, inode_num, &dir) != 0)
        return -1;

    if (dir.type != FS_TYPE_DIRECTORY ||
        dir.size % sizeof(FSDirectoryEntry) != 0)
        return -1;

    uint32_t total_slots = dir.size / sizeof(FSDirectoryEntry);

    if (total_slots > FS_DIRECT_POINTERS * FS_ENTRIES_PER_BLOCK)
        return -1;

    FILE *disk = fopen(path, "rb");

    if (disk == NULL)
        return -1;

    for (uint32_t i = 0; i < total_slots; i++)
    {
        uint32_t block_index = i / FS_ENTRIES_PER_BLOCK;
        uint32_t entry_index = i % FS_ENTRIES_PER_BLOCK;

        uint32_t block_num = dir.direct[block_index];

        if (block_num < FS_DATA_START_BLOCK ||
            block_num >= FS_TOTAL_BLOCKS)
        {
            fclose(disk);
            return -1;
        }

        FSDirectoryEntry entry;

        long offset = (long)block_num * FS_BLOCK_SIZE +
                      (long)entry_index * sizeof(FSDirectoryEntry);

        if (fseek(disk, offset, SEEK_SET) != 0 ||
            fread(&entry, sizeof(entry), 1, disk) != 1)
        {
            fclose(disk);
            return -1;
        }

        if (entry.inode_num == UINT32_MAX)
            continue;

        if (entry.inode_num >= FS_INODE_COUNT ||
            memchr(entry.name, '\0', sizeof(entry.name)) == NULL)
        {
            fclose(disk);
            return -1;
        }

        if (*count_out >= capacity)
        {
            fclose(disk);
            *count_out = 0;
            return -1;
        }

        entries[*count_out] = entry;
        (*count_out)++;
    }

    if (fclose(disk) != 0)
    {
        *count_out = 0;
        return -1;
    }

    return 0;
}


int fs_is_inode_referenced(const char *path, uint32_t parent_inode, uint32_t child_inode)
{
    if (path == NULL || parent_inode >= FS_INODE_COUNT || child_inode >= FS_INODE_COUNT)
        return -1;

    FSInode parent;

    if (fs_read_inode(path, parent_inode, &parent) != 0)
        return -1;

    if (parent.type != FS_TYPE_DIRECTORY || parent.size % sizeof(FSDirectoryEntry) != 0)
        return -1;

    uint32_t total_slots = parent.size / sizeof(FSDirectoryEntry);

    if (total_slots > FS_DIRECT_POINTERS * FS_ENTRIES_PER_BLOCK)
        return -1;

    FILE *disk = fopen(path, "rb");

    if (disk == NULL)
        return -1;

    for (uint32_t i = 0; i < total_slots; i++)
    {
        uint32_t block_index = i / FS_ENTRIES_PER_BLOCK;
        uint32_t entry_index = i % FS_ENTRIES_PER_BLOCK;

        uint32_t block_num = parent.direct[block_index];

        if (block_num < FS_DATA_START_BLOCK || block_num >= FS_TOTAL_BLOCKS)
        {
            fclose(disk);
            return -1;
        }

        FSDirectoryEntry entry;

        long offset =
            (long)block_num * FS_BLOCK_SIZE + (long)entry_index * sizeof(FSDirectoryEntry);

        if (fseek(disk, offset, SEEK_SET) != 0 || fread(&entry, sizeof(entry), 1, disk) != 1)
        {
            fclose(disk);
            return -1;
        }

        if (entry.inode_num == child_inode)
        {
            fclose(disk);
            return 1;
        }
    }

    if (fclose(disk) != 0)
        return -1;

    return 0;
}
