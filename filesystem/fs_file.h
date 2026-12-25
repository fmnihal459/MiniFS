#ifndef FS_FILE_H
#define FS_FILE_H

#include <stdint.h>
#include <stddef.h>

int fs_create_file(const char *path,
                   uint32_t parent_inode,
                   const char *name,
                   uint32_t *inode_out);

int fs_write_file(const char *path,
                  uint32_t inode_num,
                  const void *data,
                  size_t size);

int fs_read_file(const char *path,
                 uint32_t inode_num,
                 void *buffer,
                 size_t buffer_size);

int fs_delete_file(const char *path,
                   uint32_t parent_inode,
                   const char *name);

#endif