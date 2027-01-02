#ifndef FS_DIRECTORY_H
#define FS_DIRECTORY_H

#include <stdint.h>
#include "fs_config.h"

#define FS_MAX_FILENAME 59

typedef struct
{
    uint32_t inode_num;
    char name[60];

} FSDirectoryEntry;

_Static_assert(sizeof(FSDirectoryEntry) == 64, "Directory entry must be exactly 64 bytes");

int fs_add_directory_entry(const char *path, uint32_t parent_inode, const char *name,
                           uint32_t child_inode);

int fs_find_directory_entry(const char *path, uint32_t parent_inode, const char *name,
                            uint32_t *inode_out);

int fs_list_directory(const char *path, uint32_t inode_num,
                      FSDirectoryEntry *entries, uint32_t capacity,
                      uint32_t *count_out);

int fs_remove_directory_entry(const char *path, uint32_t parent_inode, const char *name);

int fs_rename_directory_entry(const char *path, uint32_t parent_inode,
                              const char *old_name, const char *new_name);

int fs_is_inode_referenced(const char *path, uint32_t parent_inode, uint32_t child_inode);

int fs_is_directory_empty(const char *path, uint32_t inode_num);

#endif
