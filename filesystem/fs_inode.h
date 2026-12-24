#ifndef FS_INODE_H
#define FS_INODE_H

#include <stdint.h>
#include "fs_config.h"

int fs_initialize_inode_table(const char *path);

int fs_read_inode(const char *path, uint32_t inode_num,
                  FSInode *inode_out);

int fs_write_inode(const char *path, uint32_t inode_num,
                   const FSInode *inode);

int fs_allocate_inode(const char *path, uint8_t type,
                      uint32_t parent_inode, uint32_t *inode_out);

int fs_free_inode(const char *path, uint32_t inode_num);

#endif